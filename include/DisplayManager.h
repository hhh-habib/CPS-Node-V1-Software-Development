#pragma once

#include <Adafruit_ST7735.h>
#include "NetworkManager.h"
#include "RadioManager.h"
#include "SafetyManager.h"
#include "SensorManager.h"

class DisplayManager {
 public:
  DisplayManager();
  void begin();
  void update(const SensorSnapshot& sensors,
              const RadioManager& radio,
              const SafetyManager& safety,
              const NetworkManager& network);

 private:
  Adafruit_ST7735 tft_;
  bool frameDrawn_ = false;
  bool alarmScreen_ = false;
  bool networkPage_ = false;
  uint32_t lastPageChangeMs_ = 0;
  uint32_t lastUpdateMs_ = 0;
  String lastTemp_;
  String lastHumidity_;
  String lastGas_;
  String lastFlame_;
  String lastRadio_;
  String lastWifi_;
  String lastStatus_;
  String lastNetwork_[7];

  void drawNormalFrame();
  void drawNetworkFrame();
  void updateNetworkPage(const RadioManager& radio, const NetworkManager& network);
  void updateNetworkField(uint8_t index, int16_t y, const String& value,
                          uint16_t color, bool twoLines = false);
  void drawAlarmScreen(const String& causes);
  void updateField(int16_t x, int16_t y, int16_t width, const String& value, uint16_t color);
  void drawTemperatureIcon(int16_t x, int16_t y);
  void drawHumidityIcon(int16_t x, int16_t y);
  static String temperatureText(const SensorSnapshot& sensors);
  static String humidityText(const SensorSnapshot& sensors);
};
