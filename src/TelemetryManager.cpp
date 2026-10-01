#include "TelemetryManager.h"

#include "NodeConfig.h"

TelemetryManager::TelemetryManager(const SensorManager& sensors,
                                   const RadioManager& radio,
                                   const SafetyManager& safety,
                                   const NetworkManager& network)
    : sensors_(sensors), radio_(radio), safety_(safety), network_(network) {}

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
  const RadioSnapshot& radio = radio_.snapshot();
  String json;
  json.reserve(4300);

  json = "{\"schema_version\":" + jsonString(NodeConfig::TELEMETRY_SCHEMA_VERSION);
  json += ",\"node_id\":" + jsonString(NodeConfig::NODE_ID);
  json += ",\"node_name\":" + jsonString(NodeConfig::NODE_NAME);
  json += ",\"node_role\":" + jsonString(NodeConfig::NODE_ROLE);
  json += ",\"capabilities\":{\"environment\":true,\"safety\":true,\"wifi\":true,\"nrf24\":true,\"tft\":true,\"radar\":false}";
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

  json += ",\"nrf24\":{";
  json += "\"hardware\":" + jsonString(radio_.hardwareStateName());
  json += ",\"initialized\":" + String(radio.initialized ? "true" : "false");
  json += ",\"chip_detected\":" + String(radio.chipDetected ? "true" : "false");
  json += ",\"listening\":" + String(radio.listening ? "true" : "false");
  json += ",\"channel\":" + String(radio.channel);
  json += ",\"data_rate\":" + jsonString(radio_.dataRateName());
  json += ",\"pa_level\":" + jsonString(radio_.paLevelName());
  json += ",\"rx_packets\":" + String(radio.rxPackets);
  json += ",\"tx_success\":" + String(radio.txSuccess);
  json += ",\"tx_failure\":" + String(radio.txFailure);
  json += ",\"init_attempts\":" + String(radio.initAttempts);
  json += ",\"init_failures\":" + String(radio.initFailures);
  json += ",\"consecutive_init_failures\":" + String(radio.consecutiveInitFailures);
  json += ",\"recoveries\":" + String(radio.recoveries);
  json += ",\"hardware_errors\":" + String(radio.hardwareErrors);
  json += ",\"invalid_rx_packets\":" + String(radio.invalidRxPackets);
  json += ",\"last_error\":" + jsonString(radio_.lastError());
  json += ",\"init_retry_interval_ms\":" + String(NodeConfig::NRF_INIT_RETRY_INTERVAL_MS);
  json += ",\"last_init_attempt_age_ms\":" + String(nowMs - radio.lastInitAttemptMs);
  json += ",\"heartbeat_ever_seen\":" + String(radio.heartbeatEverSeen ? "true" : "false");
  json += ",\"last_heartbeat_age_ms\":" + (radio.heartbeatEverSeen ? String(nowMs - radio.lastHeartbeatMs) : "null");
  json += ",\"last_rx_age_ms\":" + ageJson(radio.lastRxMs, nowMs);
  json += ",\"last_tx_age_ms\":" + ageJson(radio.lastTxMs, nowMs);
  json += ",\"peer\":" + jsonString(radio_.peerStateName());
  json += ",\"peer_ever_seen\":" + String(radio.peerEverSeen ? "true" : "false");
  json += ",\"last_packet_type\":" + jsonString(radio_.lastPacketTypeName());
  json += ",\"last_source\":" + jsonString(radio_.lastSourceName()) + "}";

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
  json += ",\"active\":" + String(network_.apActive() ? "true" : "false");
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
  json += ",\"candidate_active\":" + String(network_.candidateActive() ? "true" : "false");
  json += ",\"lkg_available\":" + String(network_.lastKnownGoodAvailable() ? "true" : "false");
  json += ",\"reconnect_enabled\":" + String(network_.reconnectEnabled() ? "true" : "false");
  json += ",\"association_attempts\":" + String(network_.reconnectCount());
  json += ",\"last_error\":" + jsonString(network_.lastError());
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
  json += ",\"ping_requests\":" + String(communication.pingRequests);
  json += ",\"wifi_requests\":" + String(communication.wifiRequests);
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
