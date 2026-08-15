#pragma once

#include <Arduino.h>
#include "CommunicationTypes.h"
#include "NetworkManager.h"
#include "RadarManager.h"
#include "SafetyManager.h"
#include "SensorManager.h"

class TelemetryManager {
 public:
  TelemetryManager(const SensorManager& sensors,
                   const RadarManager& radar,
                   const SafetyManager& safety,
                   const NetworkManager& network);
  void begin();
  void update();
  uint32_t sequence() const;
  uint32_t frameAgeMs() const;
  String buildJson(const CommunicationStats& communication) const;

 private:
  const SensorManager& sensors_;
  const RadarManager& radar_;
  const SafetyManager& safety_;
  const NetworkManager& network_;
  uint32_t sequence_ = 0;
  uint32_t frameGeneratedMs_ = 0;

  static String jsonFloat(float value, uint8_t decimals);
  static String jsonString(const String& value);
  static String ageJson(uint32_t timestampMs, uint32_t nowMs);
};
