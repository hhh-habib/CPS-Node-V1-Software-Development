#pragma once

#include <Arduino.h>
#include "SensorManager.h"

enum AlarmCause : uint8_t {
  AlarmNone = 0,
  AlarmHighGas = 1 << 0,
  AlarmHighTemperature = 1 << 1,
  AlarmFlame = 1 << 2
};

class SafetyManager {
 public:
  void begin();
  void update(const SensorSnapshot& sensors);
  bool alarmActive() const;
  uint8_t causeMask() const;
  bool hasCause(AlarmCause cause) const;
  String causesText() const;
  const char* stateName() const;

 private:
  uint8_t causes_ = AlarmNone;
  uint32_t gasSetSinceMs_ = 0;
  uint32_t gasClearSinceMs_ = 0;
  uint32_t temperatureSetSinceMs_ = 0;
  uint32_t temperatureClearSinceMs_ = 0;
  uint32_t flameSetSinceMs_ = 0;
  uint32_t flameClearSinceMs_ = 0;

  void updateGas(const SensorSnapshot& sensors, uint32_t nowMs);
  void updateTemperature(const SensorSnapshot& sensors, uint32_t nowMs);
  void updateFlame(const SensorSnapshot& sensors, uint32_t nowMs);
  void setCause(AlarmCause cause, bool active);
};
