#pragma once

#include <Arduino.h>

namespace NodeConfig {
constexpr char NODE_ID[] = "NODE-V1";
constexpr char NODE_NAME[] = "Wireless Telemetry & Command Node";
constexpr char FIRMWARE_VERSION[] = "1.0.0";

constexpr char AP_SSID[] = "node_v1";
constexpr char AP_PASSWORD[] = "piku1234";
constexpr char HOSTNAME[] = "node-v1";
constexpr uint32_t WIFI_RETRY_INTERVAL_MS = 15000;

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

constexpr uint16_t SERVO_LEFT_US = 700;
constexpr uint16_t SERVO_FRONT_US = 1500;
constexpr uint16_t SERVO_RIGHT_US = 2300;
constexpr uint8_t SERVO_LEDC_CHANNEL = 0;
constexpr uint8_t SERVO_LEDC_RESOLUTION_BITS = 14;
constexpr uint16_t SERVO_FREQUENCY_HZ = 50;
constexpr float SERVO_FREQUENCY_TOLERANCE_HZ = 1.0f;
constexpr uint32_t RADAR_STEP_INTERVAL_MS = 25;
constexpr uint8_t RADAR_STEP_DEGREES = 1;
constexpr uint8_t RADAR_SAMPLE_ANGLE_STEP = 4;
constexpr uint32_t RADAR_MANUAL_SETTLE_MS = 250;
constexpr uint32_t RADAR_MANUAL_SAMPLE_INTERVAL_MS = 250;
constexpr uint32_t ULTRASONIC_MIN_INTERVAL_MS = 70;
constexpr uint32_t ULTRASONIC_ECHO_TIMEOUT_US = 25000;
constexpr float RADAR_MIN_DISTANCE_CM = 2.0f;
constexpr float RADAR_MAX_DISTANCE_CM = 150.0f;
constexpr uint32_t RADAR_DOT_PERSISTENCE_MS = 3500;
// At roughly 10 valid samples/s, 40 entries preserve the full 3.5 s display window.
constexpr size_t RADAR_DETECTION_CAPACITY = 40;

constexpr uint32_t TELEMETRY_INTERVAL_MS = 250;
constexpr uint32_t DISPLAY_INTERVAL_MS = 400;
constexpr uint32_t SERIAL_LOG_INTERVAL_MS = 3000;
constexpr uint32_t TELEMETRY_STALE_MS = 2000;
constexpr uint32_t NODE_OFFLINE_MS = 4500;

constexpr uint16_t TFT_WIDTH = 128;
constexpr uint16_t TFT_HEIGHT = 160;
constexpr uint8_t TFT_ROTATION = 3;
}
