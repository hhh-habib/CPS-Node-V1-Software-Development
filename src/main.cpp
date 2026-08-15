#include <Arduino.h>

#include "CommunicationManager.h"
#include "DisplayManager.h"
#include "NetworkManager.h"
#include "NodeConfig.h"
#include "RadarManager.h"
#include "SafetyManager.h"
#include "SensorManager.h"
#include "TelemetryManager.h"

SensorManager sensors;
RadarManager radar;
SafetyManager safety;
NetworkManager network;
DisplayManager display;
TelemetryManager telemetry(sensors, radar, safety, network);
CommunicationManager communication(network, telemetry);

namespace {
uint32_t lastSerialLogMs = 0;

void applyPendingCommand() {
  NodeCommand command;
  if (!communication.consumeCommand(command)) return;

  bool applied = true;
  switch (command.type) {
    case NodeCommandType::RadarContinuous: applied = radar.setMode(RadarMode::Continuous); break;
    case NodeCommandType::RadarManual: applied = radar.setMode(RadarMode::Manual); break;
    case NodeCommandType::RadarStart: applied = radar.startContinuous(); break;
    case NodeCommandType::RadarPause: applied = radar.pauseContinuous(); break;
    case NodeCommandType::LookLeft: applied = radar.lookLeft(); break;
    case NodeCommandType::LookFront: applied = radar.lookFront(); break;
    case NodeCommandType::LookRight: applied = radar.lookRight(); break;
    case NodeCommandType::RadarScan: applied = radar.requestManualScan(); break;
    case NodeCommandType::None: applied = false; break;
  }
  communication.acknowledgeCommand(command.id, applied,
      applied ? "RADAR_STATE_UPDATED" : (radar.snapshot().servoReady ? "COMMAND_REJECTED" : "SERVO_NOT_READY"));
}

void logStatus() {
  const uint32_t nowMs = millis();
  if (nowMs - lastSerialLogMs < NodeConfig::SERIAL_LOG_INTERVAL_MS) return;
  lastSerialLogMs = nowMs;
  const SensorSnapshot& sensor = sensors.snapshot();
  const RadarSnapshot& radarState = radar.snapshot();
  Serial.printf("[Node] seq=%lu temp=%.1fC hum=%.1f%% mq2=%d flame=%s radar=%s/%u/%s alarm=%s heap=%u psram=%u\n",
                static_cast<unsigned long>(telemetry.sequence()), sensor.temperatureC, sensor.humidityPct,
                sensor.gasFiltered, sensor.flameDetected ? "YES" : "NO", radar.modeName(),
                radarState.angle, radarState.distanceValid ? String(radarState.distanceCm, 1).c_str() : "NO_TARGET",
                safety.causesText().c_str(), ESP.getFreeHeap(), ESP.getFreePsram());
}
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Wireless Telemetry & Command Node");
  Serial.println("ESP32-S3 bidirectional communication firmware");
  Serial.printf("[Memory] Flash=%u bytes, PSRAM=%u bytes\n", ESP.getFlashChipSize(), ESP.getPsramSize());

  sensors.begin();
  safety.begin();
  display.begin();
  radar.begin();
  network.begin();
  telemetry.begin();
  communication.begin();
}

void loop() {
  sensors.update();
  radar.update();
  safety.update(sensors.snapshot());
  network.update();
  telemetry.update();
  communication.update();
  applyPendingCommand();
  display.update(sensors.snapshot(), radar.snapshot(), safety, network);
  logStatus();
  yield();
}
