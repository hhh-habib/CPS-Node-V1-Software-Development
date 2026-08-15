#include "TelemetryManager.h"

#include "NodeConfig.h"

TelemetryManager::TelemetryManager(const SensorManager& sensors,
                                   const RadarManager& radar,
                                   const SafetyManager& safety,
                                   const NetworkManager& network)
    : sensors_(sensors), radar_(radar), safety_(safety), network_(network) {}

void TelemetryManager::begin() {
  sequence_ = 1;
  frameGeneratedMs_ = millis();
}

void TelemetryManager::update() {
  const uint32_t nowMs = millis();
  if (nowMs - frameGeneratedMs_ >= NodeConfig::TELEMETRY_INTERVAL_MS) {
    frameGeneratedMs_ = nowMs;
    ++sequence_;
  }
}

uint32_t TelemetryManager::sequence() const { return sequence_; }
uint32_t TelemetryManager::frameAgeMs() const { return millis() - frameGeneratedMs_; }

String TelemetryManager::buildJson(const CommunicationStats& communication) const {
  const uint32_t nowMs = millis();
  const SensorSnapshot& sensor = sensors_.snapshot();
  const RadarSnapshot& radar = radar_.snapshot();
  String json;
  json.reserve(5600);

  json = "{\"node_id\":" + jsonString(NodeConfig::NODE_ID);
  json += ",\"node_name\":" + jsonString(NodeConfig::NODE_NAME);
  json += ",\"seq\":" + String(sequence_);
  json += ",\"uptime_ms\":" + String(nowMs);
  json += ",\"frame_age_ms\":" + String(nowMs - frameGeneratedMs_);

  json += ",\"environment\":{";
  json += "\"temperature_c\":" + jsonFloat(sensor.temperatureC, 1);
  json += ",\"humidity_pct\":" + jsonFloat(sensor.humidityPct, 1);
  json += ",\"gas_raw\":" + String(sensor.gasRaw);
  json += ",\"gas_filtered\":" + String(sensor.gasFiltered);
  json += ",\"mq2_warming_up\":" + String(sensor.mq2WarmingUp ? "true" : "false");
  json += ",\"flame\":" + String(sensor.flameDetected ? "true" : "false");
  json += ",\"validity\":{";
  json += "\"temperature\":" + String(sensor.temperatureValid ? "true" : "false");
  json += ",\"humidity\":" + String(sensor.humidityValid ? "true" : "false");
  json += ",\"gas\":" + String(sensor.gasValid ? "true" : "false");
  json += ",\"flame\":" + String(sensor.flameValid ? "true" : "false") + "}";
  json += ",\"age_ms\":{";
  json += "\"temperature\":" + ageJson(sensor.temperatureLastValidMs, nowMs);
  json += ",\"humidity\":" + ageJson(sensor.humidityLastValidMs, nowMs);
  json += ",\"gas\":" + ageJson(sensor.gasUpdatedMs, nowMs);
  json += ",\"flame\":" + ageJson(sensor.flameUpdatedMs, nowMs) + "}}";

  json += ",\"radar\":{";
  json += "\"mode\":" + jsonString(radar_.modeName());
  json += ",\"running\":" + String(radar.running ? "true" : "false");
  json += ",\"servo_ready\":" + String(radar.servoReady ? "true" : "false");
  json += ",\"angle\":" + String(radar.angle);
  json += ",\"sample_angle\":" + String(radar.sampleAngle);
  json += ",\"direction\":" + jsonString(radar_.directionName());
  json += ",\"distance_cm\":" + jsonFloat(radar.distanceCm, 1);
  json += ",\"distance_valid\":" + String(radar.distanceValid ? "true" : "false");
  json += ",\"ultrasonic_status\":" + jsonString(radar_.ultrasonicStatusName());
  json += ",\"sample_seq\":" + String(radar.sampleSequence);
  json += ",\"sample_age_ms\":" + ageJson(radar.sampleUpdatedMs, nowMs);
  json += ",\"max_range_cm\":" + String(NodeConfig::RADAR_MAX_DISTANCE_CM, 0);
  json += ",\"dot_persistence_ms\":" + String(NodeConfig::RADAR_DOT_PERSISTENCE_MS);
  json += ",\"detections\":[";
  bool firstDetection = true;
  for (size_t i = 0; i < radar_.detectionCount(); ++i) {
    const RadarDetection& detection = radar_.detectionAt(i);
    const uint32_t age = nowMs - detection.measuredMs;
    if (age > NodeConfig::RADAR_DOT_PERSISTENCE_MS) continue;
    if (!firstDetection) json += ',';
    firstDetection = false;
    json += '[';
    json += String(detection.angle);
    json += ',';
    json += String(detection.distanceCm, 1);
    json += ',';
    json += String(age);
    json += ']';
  }
  json += "]}";

  json += ",\"alarm\":{";
  json += "\"active\":" + String(safety_.alarmActive() ? "true" : "false");
  json += ",\"state\":" + jsonString(safety_.stateName());
  json += ",\"cause_mask\":" + String(safety_.causeMask());
  json += ",\"causes\":[";
  bool firstCause = true;
  if (safety_.hasCause(AlarmFlame)) { json += "\"FLAME\""; firstCause = false; }
  if (safety_.hasCause(AlarmHighGas)) { if (!firstCause) json += ','; json += "\"HIGH_GAS\""; firstCause = false; }
  if (safety_.hasCause(AlarmHighTemperature)) { if (!firstCause) json += ','; json += "\"HIGH_TEMPERATURE\""; }
  json += "],\"summary\":" + jsonString(safety_.causesText()) + "}";

  json += ",\"thresholds\":{";
  json += "\"gas_alarm_raw\":" + String(NodeConfig::GAS_ALARM_THRESHOLD);
  json += ",\"gas_clear_raw\":" + String(NodeConfig::GAS_CLEAR_THRESHOLD);
  json += ",\"temperature_alarm_c\":" + String(NodeConfig::TEMPERATURE_ALARM_C, 1);
  json += ",\"temperature_clear_c\":" + String(NodeConfig::TEMPERATURE_CLEAR_C, 1) + "}";

  json += ",\"wifi\":{";
  json += "\"ap\":{";
  json += "\"ssid\":" + jsonString(NodeConfig::AP_SSID);
  json += ",\"ip\":" + jsonString(network_.apIp());
  json += ",\"clients\":" + String(network_.apClients()) + "}";
  json += ",\"sta\":{";
  json += "\"configured\":" + String(network_.staConfigured() ? "true" : "false");
  json += ",\"connected\":" + String(network_.staConnected() ? "true" : "false");
  json += ",\"status\":" + jsonString(network_.staStatusName());
  json += ",\"ssid\":" + jsonString(network_.staSsid());
  json += ",\"ip\":" + jsonString(network_.staIp());
  json += ",\"rssi\":" + String(network_.rssi());
  json += ",\"channel\":" + String(network_.channel());
  json += ",\"quality_pct\":" + String(network_.linkQualityPercent());
  json += ",\"quality\":" + jsonString(network_.linkQualityLabel()) + "}";
  json += ",\"hostname\":" + jsonString(NodeConfig::HOSTNAME);
  json += ",\"mdns_active\":" + String(network_.mdnsActive() ? "true" : "false");
  json += ",\"mdns_url\":" + jsonString(network_.mdnsUrl()) + "}";

  json += ",\"system\":{";
  json += "\"mcu\":" + jsonString(ESP.getChipModel());
  json += ",\"firmware\":" + jsonString(NodeConfig::FIRMWARE_VERSION);
  json += ",\"build\":" + jsonString(String(__DATE__) + " " + __TIME__);
  json += ",\"free_heap\":" + String(ESP.getFreeHeap());
  json += ",\"free_psram\":" + String(ESP.getFreePsram());
  json += ",\"flash_bytes\":" + String(ESP.getFlashChipSize()) + "}";

  json += ",\"communication\":{";
  json += "\"telemetry_hz\":" + String(1000.0f / NodeConfig::TELEMETRY_INTERVAL_MS, 1);
  json += ",\"frames_served\":" + String(communication.telemetryFramesServed);
  json += ",\"commands_received\":" + String(communication.commandsReceived);
  json += ",\"last_command_id\":" + String(communication.lastCommandId);
  json += ",\"last_command\":" + jsonString(communication.lastCommand);
  json += ",\"last_ack\":" + jsonString(communication.lastCommandAck);
  json += ",\"last_command_age_ms\":" + ageJson(communication.lastCommandReceivedMs, nowMs);
  json += ",\"last_command_apply_latency_ms\":";
  if (communication.lastCommandAppliedMs != 0 && communication.lastCommandAck.startsWith("APPLIED")) {
    json += String(communication.lastCommandAppliedMs - communication.lastCommandReceivedMs);
  } else {
    json += "null";
  }
  json += ",\"api_errors\":" + String(communication.apiErrors) + "}}";
  return json;
}

String TelemetryManager::jsonFloat(float value, uint8_t decimals) {
  return isnan(value) ? "null" : String(value, static_cast<unsigned int>(decimals));
}

String TelemetryManager::jsonString(const String& value) {
  String result = "\"";
  result.reserve(value.length() + 4);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value.charAt(i);
    if (c == '"' || c == '\\') result += '\\';
    if (static_cast<uint8_t>(c) >= 0x20) result += c;
  }
  result += '"';
  return result;
}

String TelemetryManager::ageJson(uint32_t timestampMs, uint32_t nowMs) {
  return timestampMs == 0 ? "null" : String(nowMs - timestampMs);
}
