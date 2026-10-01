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
  pinMode(PinConfig::TFT_CS, OUTPUT);
  pinMode(PinConfig::NRF_CSN, OUTPUT);
  pinMode(PinConfig::NRF_CE, OUTPUT);
  digitalWrite(PinConfig::TFT_CS, HIGH);
  digitalWrite(PinConfig::NRF_CSN, HIGH);
  digitalWrite(PinConfig::NRF_CE, LOW);
  SPI.begin(PinConfig::SPI_SCK, PinConfig::SPI_MISO, PinConfig::SPI_MOSI, PinConfig::TFT_CS);
  tft_.initR(INITR_BLACKTAB);
  tft_.setRotation(NodeConfig::TFT_ROTATION);
  tft_.fillScreen(BG);
  tft_.setTextWrap(false);
  digitalWrite(PinConfig::TFT_CS, HIGH);
  digitalWrite(PinConfig::NRF_CSN, HIGH);
  drawNormalFrame();
  lastPageChangeMs_ = millis();
}

void DisplayManager::update(const SensorSnapshot& sensors,
                            const RadioManager& radio,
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
  if (alarmScreen_ || !frameDrawn_) {
    networkPage_ = false;
    lastPageChangeMs_ = nowMs;
    drawNormalFrame();
  } else if (nowMs - lastPageChangeMs_ >= NodeConfig::DISPLAY_PAGE_INTERVAL_MS) {
    networkPage_ = !networkPage_;
    lastPageChangeMs_ = nowMs;
    if (networkPage_) drawNetworkFrame();
    else drawNormalFrame();
  }
  if (networkPage_) {
    updateNetworkPage(radio, network);
    return;
  }

  const String temp = temperatureText(sensors);
  const String humidity = humidityText(sensors);
  const String gas = sensors.mq2WarmingUp ? String(sensors.gasFiltered) + " WARM" : String(sensors.gasFiltered);
  const String flame = sensors.flameValid ? (sensors.flameDetected ? "DETECTED" : "CLEAR") : "INVALID";
  const String wifi = network.staConnected() ? String("STA ") + network.rssi() + "dBm" : "AP ONLY";
  const String radioValue = radio.hardwareStateName();
  const String status = String("PEER ") + radio.peerStateName();

  if (temp != lastTemp_) { updateField(32, 22, 45, temp, sensors.temperatureValid ? VALUE : WARN); lastTemp_ = temp; }
  if (humidity != lastHumidity_) { updateField(112, 22, 45, humidity, sensors.humidityValid ? VALUE : WARN); lastHumidity_ = humidity; }
  if (gas != lastGas_) { updateField(55, 40, 102, gas, sensors.mq2WarmingUp ? WARN : VALUE); lastGas_ = gas; }
  if (flame != lastFlame_) { updateField(55, 57, 102, flame, sensors.flameDetected ? ALARM : SAFE); lastFlame_ = flame; }
  if (wifi != lastWifi_) { updateField(55, 74, 102, wifi, network.staConnected() ? SAFE : WARN); lastWifi_ = wifi; }
  if (radioValue != lastRadio_) { updateField(55, 91, 102, radioValue, radio.snapshot().initialized ? SAFE : ALARM); lastRadio_ = radioValue; }
  if (status != lastStatus_) { updateField(55, 108, 102, status, VALUE); lastStatus_ = status; }
}

void DisplayManager::drawNetworkFrame() {
  tft_.fillScreen(BG);
  tft_.fillRect(0, 0, 160, 16, HEADER);
  tft_.setTextColor(VALUE, HEADER);
  tft_.setTextSize(1);
  tft_.setCursor(22, 4);
  tft_.print("NODE V1 NETWORK");
  tft_.drawFastHLine(0, 17, 160, LABEL);
  for (String& field : lastNetwork_) field = "";
  frameDrawn_ = true;
  alarmScreen_ = false;
}

void DisplayManager::updateNetworkPage(const RadioManager& radio, const NetworkManager& network) {
  const bool connected = network.staConnected();
  const String staState = network.staStatusName();
  const String ssid = network.staSsid();
  // Friendly spelling fits the 160-pixel screen; API status strings stay intact.
  const String displayState = staState == "NOT_CONFIGURED" ? "NOT CONFIGURED" : staState;
  updateNetworkField(0, 20, String("STA ") + displayState, connected ? SAFE : WARN);
  updateNetworkField(1, 33, String(connected ? "SSID " : "TARGET ") +
                     (ssid.isEmpty() ? "--" : ssid), VALUE, true);
  updateNetworkField(2, 56, connected ? String("STA IP ") + network.staIp() : "STA IP -- UNAVAILABLE",
                     connected ? SAFE : WARN);
  updateNetworkField(3, 70, network.apActive() ? "AP ACTIVE" : "AP ERROR", network.apActive() ? SAFE : ALARM);
  updateNetworkField(4, 83, String("SSID ") + NodeConfig::AP_SSID, VALUE, true);
  updateNetworkField(5, 106, String("AP IP ") + network.apIp(), LABEL);
  updateNetworkField(6, 119, String("NRF ") + radio.hardwareStateName() + " PEER " + radio.peerStateName(),
                     radio.snapshot().initialized ? VALUE : WARN);
}

void DisplayManager::updateNetworkField(uint8_t index, int16_t y, const String& value,
                                        uint16_t color, bool twoLines) {
  if (lastNetwork_[index] == value) return;
  lastNetwork_[index] = value;
  tft_.fillRect(4, y, 152, twoLines ? 18 : 9, BG);
  tft_.setTextColor(color, BG);
  tft_.setTextSize(1);
  tft_.setCursor(4, y);
  tft_.print(value.substring(0, 25));
  if (twoLines) {
    tft_.setCursor(4, y + 10);
    tft_.print(value.substring(25, 50));
  }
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
  tft_.setCursor(4, 74); tft_.print("WIFI");
  tft_.setCursor(4, 91); tft_.print("NRF24");
  tft_.setCursor(4, 108); tft_.print("STATUS");
  frameDrawn_ = true;
  alarmScreen_ = false;
  lastTemp_ = lastHumidity_ = lastGas_ = lastFlame_ = lastRadio_ = lastWifi_ = lastStatus_ = "";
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
