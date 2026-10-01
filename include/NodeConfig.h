#pragma once

#include <Arduino.h>

namespace NodeConfig {
constexpr char NODE_ID[] = "NODE_V1";
constexpr char NODE_NAME[] = "CPS Node V1";
constexpr char NODE_ROLE[] = "fixed_environment_rf_node";
constexpr char TELEMETRY_SCHEMA_VERSION[] = "1.1.0";
constexpr char FIRMWARE_VERSION[] = "1.1.0";

constexpr char AP_SSID[] = "IUB-IRCPS";
constexpr char AP_PASSWORD[] = "piku1234";
constexpr uint8_t AP_IP[4] = {192, 168, 10, 1};
constexpr uint8_t AP_GATEWAY[4] = {192, 168, 10, 1};
constexpr uint8_t AP_SUBNET[4] = {255, 255, 255, 0};
constexpr uint8_t AP_WIFI_CHANNEL = 1;
constexpr char HOSTNAME[] = "node-v1";
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 15000;
// Candidate timings match the read-only coordinator policy; retry pacing is unchanged.
constexpr uint32_t WIFI_CANDIDATE_TIMEOUT_MS = 20000;
constexpr uint32_t WIFI_CANDIDATE_CONFIRM_MS = 3000;

constexpr uint32_t FAST_SENSOR_INTERVAL_MS = 100;
constexpr uint32_t DHT_INTERVAL_MS = 2500;
constexpr uint32_t MQ2_WARMUP_MS = 60000;
constexpr size_t MQ2_FILTER_SAMPLES = 16;

// Raw ADC engineering defaults. Tune after characterizing the installed MQ-2.
constexpr int GAS_ALARM_THRESHOLD = 2500;
constexpr int GAS_CLEAR_THRESHOLD = 2300;
constexpr float TEMPERATURE_ALARM_C = 50.0f;
constexpr float TEMPERATURE_CLEAR_C = 47.0f;
constexpr uint32_t GAS_DEBOUNCE_MS = 1500;
constexpr uint32_t TEMPERATURE_DEBOUNCE_MS = 1000;
constexpr uint32_t FLAME_DEBOUNCE_MS = 100;
constexpr uint32_t ALARM_CLEAR_DEBOUNCE_MS = 500;

constexpr uint8_t NRF_CHANNEL = 76;
constexpr uint32_t NRF_SPI_SPEED_HZ = 4000000;
constexpr uint8_t NRF_RETRY_DELAY = 5;
constexpr uint8_t NRF_RETRY_COUNT = 8;
constexpr uint32_t NRF_PEER_STALE_MS = 5000;
constexpr uint32_t NRF_INIT_RETRY_INTERVAL_MS = 5000;
constexpr uint32_t NRF_HEALTH_INTERVAL_MS = 1000;
constexpr uint8_t NRF_PROTOCOL_VERSION = 1;
constexpr uint8_t NRF_NODE_ADDRESS[5] = {'N', 'V', '1', '0', '1'};
constexpr uint8_t NRF_PIKU_ADDRESS[5] = {'P', '2', '1', 'R', 'A'};

constexpr uint32_t TELEMETRY_INTERVAL_MS = 250;
constexpr uint32_t DISPLAY_INTERVAL_MS = 400;
constexpr uint32_t DISPLAY_PAGE_INTERVAL_MS = 5000;
constexpr uint32_t SERIAL_LOG_INTERVAL_MS = 3000;
constexpr uint32_t TELEMETRY_STALE_MS = 2000;
constexpr uint32_t NODE_OFFLINE_MS = 4500;

constexpr uint16_t TFT_WIDTH = 128;
constexpr uint16_t TFT_HEIGHT = 160;
constexpr uint8_t TFT_ROTATION = 3;
}
