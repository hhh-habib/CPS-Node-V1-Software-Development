#pragma once

#include <Arduino.h>
#include <DHT.h>
#include "NodeConfig.h"

struct SensorSnapshot {
  float temperatureC = NAN;
  float humidityPct = NAN;
  bool temperatureValid = false;
  bool humidityValid = false;
  uint32_t temperatureLastValidMs = 0;
  uint32_t humidityLastValidMs = 0;
  uint32_t dhtLastAttemptMs = 0;
  int gasRaw = 0;
  int gasFiltered = 0;
  bool gasValid = false;
  bool mq2WarmingUp = true;
  uint32_t gasUpdatedMs = 0;
  bool flameDetected = false;
  bool flameValid = false;
  uint32_t flameUpdatedMs = 0;
};

class SensorManager {
 public:
  SensorManager();
  void begin();
  void update();
  void updateFast();
  void updateBackground();
  const SensorSnapshot& snapshot() const;

 private:
  DHT dht_;
  SensorSnapshot snapshot_;
  uint32_t startedMs_ = 0;
  uint32_t lastFastReadMs_ = 0;
  uint32_t lastDhtReadMs_ = 0;
  int gasSamples_[NodeConfig::MQ2_FILTER_SAMPLES] = {};
  size_t gasSampleCount_ = 0;
  size_t gasSampleIndex_ = 0;
  int32_t gasSampleSum_ = 0;

  void updateFastSensors(uint32_t nowMs);
  void updateDht(uint32_t nowMs);
  void pushGasSample(int raw);
};
