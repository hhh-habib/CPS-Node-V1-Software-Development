#include "SafetyManager.h"

#include "NodeConfig.h"

void SafetyManager::begin() { causes_ = AlarmNone; }

void SafetyManager::update(const SensorSnapshot& sensors) {
  const uint32_t nowMs = millis();
  updateGas(sensors, nowMs);
  updateTemperature(sensors, nowMs);
  updateFlame(sensors, nowMs);
}

bool SafetyManager::alarmActive() const { return causes_ != AlarmNone; }
uint8_t SafetyManager::causeMask() const { return causes_; }
bool SafetyManager::hasCause(AlarmCause cause) const { return (causes_ & cause) != 0; }
const char* SafetyManager::stateName() const { return alarmActive() ? "ALARM" : "NORMAL"; }

String SafetyManager::causesText() const {
  if (!alarmActive()) return "NONE";
  String text;
  if (hasCause(AlarmFlame)) text += "FLAME";
  if (hasCause(AlarmHighGas)) {
    if (text.length()) text += " + ";
    text += "HIGH GAS";
  }
  if (hasCause(AlarmHighTemperature)) {
    if (text.length()) text += " + ";
    text += "HIGH TEMPERATURE";
  }
  return text;
}

void SafetyManager::updateGas(const SensorSnapshot& sensors, uint32_t nowMs) {
  if (!sensors.gasValid || sensors.mq2WarmingUp) {
    setCause(AlarmHighGas, false);
    gasSetSinceMs_ = gasClearSinceMs_ = 0;
    return;
  }
  if (!hasCause(AlarmHighGas)) {
    gasClearSinceMs_ = 0;
    if (sensors.gasFiltered >= NodeConfig::GAS_ALARM_THRESHOLD) {
      if (gasSetSinceMs_ == 0) gasSetSinceMs_ = nowMs;
      if (nowMs - gasSetSinceMs_ >= NodeConfig::GAS_DEBOUNCE_MS) setCause(AlarmHighGas, true);
    } else {
      gasSetSinceMs_ = 0;
    }
  } else {
    gasSetSinceMs_ = 0;
    if (sensors.gasFiltered <= NodeConfig::GAS_CLEAR_THRESHOLD) {
      if (gasClearSinceMs_ == 0) gasClearSinceMs_ = nowMs;
      if (nowMs - gasClearSinceMs_ >= NodeConfig::ALARM_CLEAR_DEBOUNCE_MS) setCause(AlarmHighGas, false);
    } else {
      gasClearSinceMs_ = 0;
    }
  }
}

void SafetyManager::updateTemperature(const SensorSnapshot& sensors, uint32_t nowMs) {
  if (!sensors.temperatureValid) {
    temperatureSetSinceMs_ = temperatureClearSinceMs_ = 0;
    return;
  }
  if (!hasCause(AlarmHighTemperature)) {
    temperatureClearSinceMs_ = 0;
    if (sensors.temperatureC >= NodeConfig::TEMPERATURE_ALARM_C) {
      if (temperatureSetSinceMs_ == 0) temperatureSetSinceMs_ = nowMs;
      if (nowMs - temperatureSetSinceMs_ >= NodeConfig::TEMPERATURE_DEBOUNCE_MS) {
        setCause(AlarmHighTemperature, true);
      }
    } else {
      temperatureSetSinceMs_ = 0;
    }
  } else {
    temperatureSetSinceMs_ = 0;
    if (sensors.temperatureC <= NodeConfig::TEMPERATURE_CLEAR_C) {
      if (temperatureClearSinceMs_ == 0) temperatureClearSinceMs_ = nowMs;
      if (nowMs - temperatureClearSinceMs_ >= NodeConfig::ALARM_CLEAR_DEBOUNCE_MS) {
        setCause(AlarmHighTemperature, false);
      }
    } else {
      temperatureClearSinceMs_ = 0;
    }
  }
}

void SafetyManager::updateFlame(const SensorSnapshot& sensors, uint32_t nowMs) {
  if (!sensors.flameValid) return;
  if (!hasCause(AlarmFlame)) {
    flameClearSinceMs_ = 0;
    if (sensors.flameDetected) {
      if (flameSetSinceMs_ == 0) flameSetSinceMs_ = nowMs;
      if (nowMs - flameSetSinceMs_ >= NodeConfig::FLAME_DEBOUNCE_MS) setCause(AlarmFlame, true);
    } else {
      flameSetSinceMs_ = 0;
    }
  } else {
    flameSetSinceMs_ = 0;
    if (!sensors.flameDetected) {
      if (flameClearSinceMs_ == 0) flameClearSinceMs_ = nowMs;
      if (nowMs - flameClearSinceMs_ >= NodeConfig::ALARM_CLEAR_DEBOUNCE_MS) setCause(AlarmFlame, false);
    } else {
      flameClearSinceMs_ = 0;
    }
  }
}

void SafetyManager::setCause(AlarmCause cause, bool active) {
  if (active) causes_ |= cause;
  else causes_ &= static_cast<uint8_t>(~cause);
}
