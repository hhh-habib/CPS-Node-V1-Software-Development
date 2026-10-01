#include "SensorManager.h"

#include "PinConfig.h"

SensorManager::SensorManager() : dht_(PinConfig::DHT22, DHT22) {}

void SensorManager::begin() {
  pinMode(PinConfig::MQ2, INPUT);
  pinMode(PinConfig::FLAME_DIGITAL, INPUT);
  analogReadResolution(12);
  dht_.begin();
  startedMs_ = millis();
  updateFastSensors(startedMs_);
  updateDht(startedMs_);
}

void SensorManager::update() {
  updateFast();
  updateBackground();
}

void SensorManager::updateFast() {
  const uint32_t nowMs = millis();
  if (lastFastReadMs_ == 0 || nowMs - lastFastReadMs_ >= NodeConfig::FAST_SENSOR_INTERVAL_MS) {
    updateFastSensors(nowMs);
  }
}

void SensorManager::updateBackground() {
  const uint32_t nowMs = millis();
  if (lastDhtReadMs_ == 0 || nowMs - lastDhtReadMs_ >= NodeConfig::DHT_INTERVAL_MS) {
    updateDht(nowMs);
  }
}

const SensorSnapshot& SensorManager::snapshot() const { return snapshot_; }

void SensorManager::updateFastSensors(uint32_t nowMs) {
  lastFastReadMs_ = nowMs;
  const int raw = analogRead(PinConfig::MQ2);
  pushGasSample(raw);
  snapshot_.gasRaw = raw;
  snapshot_.gasFiltered = gasSampleCount_ == 0 ? raw : gasSampleSum_ / static_cast<int32_t>(gasSampleCount_);
  snapshot_.gasValid = true;
  snapshot_.mq2WarmingUp = nowMs - startedMs_ < NodeConfig::MQ2_WARMUP_MS;
  snapshot_.gasUpdatedMs = nowMs;
  snapshot_.flameDetected = digitalRead(PinConfig::FLAME_DIGITAL) == LOW;
  snapshot_.flameValid = true;
  snapshot_.flameUpdatedMs = nowMs;
}

void SensorManager::updateDht(uint32_t nowMs) {
  lastDhtReadMs_ = nowMs;
  snapshot_.dhtLastAttemptMs = nowMs;
  const float temperature = dht_.readTemperature();
  const float humidity = dht_.readHumidity();
  snapshot_.temperatureValid = !isnan(temperature);
  snapshot_.humidityValid = !isnan(humidity);
  if (snapshot_.temperatureValid) {
    snapshot_.temperatureC = temperature;
    snapshot_.temperatureLastValidMs = nowMs;
  }
  if (snapshot_.humidityValid) {
    snapshot_.humidityPct = humidity;
    snapshot_.humidityLastValidMs = nowMs;
  }
}

void SensorManager::pushGasSample(int raw) {
  if (gasSampleCount_ < NodeConfig::MQ2_FILTER_SAMPLES) {
    gasSamples_[gasSampleIndex_] = raw;
    gasSampleSum_ += raw;
    ++gasSampleCount_;
  } else {
    gasSampleSum_ -= gasSamples_[gasSampleIndex_];
    gasSamples_[gasSampleIndex_] = raw;
    gasSampleSum_ += raw;
  }
  gasSampleIndex_ = (gasSampleIndex_ + 1) % NodeConfig::MQ2_FILTER_SAMPLES;
}
