#include <Arduino.h>

#include "CommunicationManager.h"
#include "DisplayManager.h"
#include "NetworkManager.h"
#include "NodeConfig.h"
#include "RadioManager.h"
#include "SafetyManager.h"
#include "SensorManager.h"
#include "TelemetryManager.h"

SensorManager sensors;
RadioManager radio;
SafetyManager safety;
NetworkManager network;
DisplayManager display;
TelemetryManager telemetry(sensors, radio, safety, network);
CommunicationManager communication(network, telemetry);

namespace {
uint32_t lastSerialLogMs = 0;

void logStatus() {
  const uint32_t nowMs = millis();
  if (nowMs - lastSerialLogMs < NodeConfig::SERIAL_LOG_INTERVAL_MS) return;
  lastSerialLogMs = nowMs;
  const SensorSnapshot& sensor = sensors.snapshot();
  const RadioSnapshot& radioState = radio.snapshot();
  Serial.printf("[Node] seq=%lu temp=%.1fC hum=%.1f%% mq2=%d flame=%s nrf=%s peer=%s rx=%lu alarm=%s heap=%u psram=%u\n",
                static_cast<unsigned long>(telemetry.sequence()), sensor.temperatureC, sensor.humidityPct,
                sensor.gasFiltered, sensor.flameDetected ? "YES" : "NO", radio.hardwareStateName(),
                radio.peerStateName(), static_cast<unsigned long>(radioState.rxPackets),
                safety.causesText().c_str(), ESP.getFreeHeap(), ESP.getFreePsram());
}
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("CPS Node V1");
  Serial.println("ESP32-S3 fixed environmental and dual-wireless firmware");
  Serial.printf("[Memory] Flash=%u bytes, PSRAM=%u bytes\n", ESP.getFlashChipSize(), ESP.getPsramSize());

  sensors.begin();
  safety.begin();
  display.begin();
  radio.begin();
  network.begin();
  telemetry.begin();
  communication.begin();
}

void loop() {
  sensors.updateFast();
  safety.update(sensors.snapshot());
  network.update();
  radio.update();
  telemetry.update();
  communication.update();
  // DHT22 is an existing bounded library read. Service communication around it,
  // and evaluate new temperature validity before the next HTTP/TFT presentation.
  sensors.updateBackground();
  sensors.updateFast();
  safety.update(sensors.snapshot());
  network.update();
  radio.update();
  communication.update();
  display.update(sensors.snapshot(), radio, safety, network);
  logStatus();
  yield();
}
