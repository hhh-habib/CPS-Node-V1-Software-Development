#pragma once

namespace PinConfig {
constexpr int MQ2 = 4;
constexpr int DHT22 = 5;
constexpr int FLAME_DIGITAL = 6;

constexpr int TFT_RST = 8;
constexpr int TFT_DC = 9;
constexpr int TFT_CS = 10;
constexpr int TFT_MOSI = 11;
constexpr int TFT_SCK = 12;
constexpr int TFT_MISO = -1;

constexpr int ULTRASONIC_TRIG = 14;
constexpr int ULTRASONIC_ECHO = 15;
constexpr int SERVO = 16;

// GPIO1/2, 7, 13, 17-21 and the remaining expansion pins stay unassigned.
}
