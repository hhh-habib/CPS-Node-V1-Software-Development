#include "DisplayManager.h"

#include <SPI.h>
#include "NodeConfig.h"
#include "PinConfig.h"

namespace {
constexpr uint16_t BG = ST77XX_BLACK;
constexpr uint16_t HEADER = ST77XX_BLUE;
constexpr uint16_t LABEL = ST77XX_CYAN;
constexpr uint16_t VALUE = ST77XX_WHITE;
constexpr uint16_t SAFE = ST77XX_GREEN;
constexpr uint16_t WARN = ST77XX_YELLOW;
constexpr uint16_t ALARM = ST77XX_RED;
}

DisplayManager::DisplayManager() : tft_(PinConfig::TFT_CS, PinConfig::TFT_DC, PinConfig::TFT_RST) {}

void DisplayManager::begin() {
  SPI.begin(PinConfig::TFT_SCK, PinConfig::TFT_MISO, PinConfig::TFT_MOSI, PinConfig::TFT_CS);
  tft_.initR(INITR_BLACKTAB);
  tft_.setRotation(NodeConfig::TFT_ROTATION);
  tft_.fillScreen(BG);
  tft_.setTextWrap(false);
  drawNormalFrame();
}

void DisplayManager::update(const SensorSnapshot& sensors,
                            const RadarSnapshot& radar,
                            const SafetyManager& safety,
                            const NetworkManager& network) {
  const uint32_t nowMs = millis();
  if (nowMs - lastUpdateMs_ < NodeConfig::DISPLAY_INTERVAL_MS) return;
  lastUpdateMs_ = nowMs;

  if (safety.alarmActive()) {
    String causes;
    if (safety.hasCause(AlarmFlame)) causes = "FLAME";
    if (safety.hasCause(AlarmHighGas)) causes += (causes.length() ? " + GAS" : "HIGH GAS");
    if (safety.hasCause(AlarmHighTemperature)) causes += (causes.length() ? " + TEMP" : "HIGH TEMP");
    if (!alarmScreen_ || causes != lastStatus_) drawAlarmScreen(causes);
    lastStatus_ = causes;
    return;
  }
  if (alarmScreen_ || !frameDrawn_) drawNormalFrame();

  const String temp = temperatureText(sensors);
  const String humidity = humidityText(sensors);
  const String gas = sensors.mq2WarmingUp ? String(sensors.gasFiltered) + " WARM" : String(sensors.gasFiltered);
  const String flame = sensors.flameValid ? (sensors.flameDetected ? "DETECTED" : "CLEAR") : "INVALID";
  const String radarValue = radarText(radar);
  const String wifi = network.staConnected() ? String("STA ") + network.rssi() + "dBm" : "AP ONLY";
  const String status = String(radar.mode == RadarMode::Continuous ? "CONT A" : "MAN A") + radar.angle + " " +
                        (radar.running ? radar.direction == RadarDirection::Right ? "L>R" : "R>L" : "PAUSED");

  if (temp != lastTemp_) { updateField(32, 22, 45, temp, sensors.temperatureValid ? VALUE : WARN); lastTemp_ = temp; }
  if (humidity != lastHumidity_) { updateField(112, 22, 45, humidity, sensors.humidityValid ? VALUE : WARN); lastHumidity_ = humidity; }
  if (gas != lastGas_) { updateField(55, 40, 102, gas, sensors.mq2WarmingUp ? WARN : VALUE); lastGas_ = gas; }
  if (flame != lastFlame_) { updateField(55, 57, 102, flame, sensors.flameDetected ? ALARM : SAFE); lastFlame_ = flame; }
  if (radarValue != lastRadar_) { updateField(55, 74, 102, radarValue, radar.distanceValid ? VALUE : WARN); lastRadar_ = radarValue; }
  if (wifi != lastWifi_) { updateField(55, 91, 102, wifi, network.staConnected() ? SAFE : WARN); lastWifi_ = wifi; }
  if (status != lastStatus_) { updateField(55, 108, 102, status, SAFE); lastStatus_ = status; }
}

void DisplayManager::drawNormalFrame() {
  tft_.fillScreen(BG);
  tft_.fillRect(0, 0, 160, 16, HEADER);
  tft_.setTextColor(ST77XX_WHITE, HEADER);
  tft_.setTextSize(1);
  tft_.setCursor(22, 4);
  tft_.print("NODE V1 TELEMETRY");
  tft_.drawFastHLine(0, 17, 160, LABEL);
  drawTemperatureIcon(4, 22);
  drawHumidityIcon(83, 22);
  tft_.setTextColor(LABEL, BG);
  tft_.setCursor(4, 40); tft_.print("MQ2 RAW");
  tft_.setCursor(4, 57); tft_.print("FLAME");
  tft_.setCursor(4, 74); tft_.print("RADAR");
  tft_.setCursor(4, 91); tft_.print("WIFI");
  tft_.setCursor(4, 108); tft_.print("MODE");
  frameDrawn_ = true;
  alarmScreen_ = false;
  lastTemp_ = lastHumidity_ = lastGas_ = lastFlame_ = lastRadar_ = lastWifi_ = lastStatus_ = "";
}

void DisplayManager::drawAlarmScreen(const String& causes) {
  tft_.fillScreen(ALARM);
  tft_.setTextColor(ST77XX_WHITE, ALARM);
  tft_.setTextSize(3);
  tft_.setCursor(28, 12);
  tft_.print("ALARM");
  tft_.drawFastHLine(8, 40, 144, ST77XX_WHITE);
  tft_.setTextSize(2);
  String line1 = causes;
  String line2;
  const int split = causes.indexOf(" + ");
  if (split > 0) {
    line1 = causes.substring(0, split);
    line2 = causes.substring(split + 3);
  }
  tft_.setCursor(8, 54); tft_.print(line1.substring(0, 12));
  if (!line2.isEmpty()) { tft_.setCursor(8, 82); tft_.print(line2.substring(0, 12)); }
  tft_.setTextSize(1);
  tft_.setCursor(17, 115); tft_.print("HAZARD STILL ACTIVE");
  frameDrawn_ = false;
  alarmScreen_ = true;
}

void DisplayManager::updateField(int16_t x, int16_t y, int16_t width,
                                 const String& value, uint16_t color) {
  tft_.fillRect(x, y, width, 10, BG);
  tft_.setTextColor(color, BG);
  tft_.setTextSize(1);
  tft_.setCursor(x, y);
  tft_.print(value);
}

void DisplayManager::drawTemperatureIcon(int16_t x, int16_t y) {
  tft_.drawCircle(x + 5, y + 6, 3, LABEL);
  tft_.drawFastVLine(x + 5, y, 6, LABEL);
  tft_.setTextColor(LABEL, BG); tft_.setCursor(x + 11, y); tft_.print("T");
}

void DisplayManager::drawHumidityIcon(int16_t x, int16_t y) {
  tft_.fillTriangle(x + 4, y, x, y + 7, x + 8, y + 7, LABEL);
  tft_.fillCircle(x + 4, y + 7, 4, LABEL);
  tft_.setTextColor(LABEL, BG); tft_.setCursor(x + 11, y); tft_.print("H");
}

String DisplayManager::temperatureText(const SensorSnapshot& sensors) {
  if (isnan(sensors.temperatureC)) return "--.-C";
  return String(sensors.temperatureC, 1) + "C" + (sensors.temperatureValid ? "" : "*");
}

String DisplayManager::humidityText(const SensorSnapshot& sensors) {
  if (isnan(sensors.humidityPct)) return "--%";
  return String(sensors.humidityPct, 0) + "%" + (sensors.humidityValid ? "" : "*");
}

String DisplayManager::radarText(const RadarSnapshot& radar) {
  return String("S") + radar.sampleAngle + " " +
         (radar.distanceValid ? String(radar.distanceCm, 0) + "cm" : "---");
}
