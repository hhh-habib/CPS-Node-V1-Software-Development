#pragma once

#include <Arduino.h>

class ServoScanner {
 public:
  explicit ServoScanner(int pin);
  bool begin();
  bool writeLogicalAngle(uint8_t logicalAngle);
  uint8_t logicalAngle() const;
  uint16_t pulseWidthUs() const;
  bool isReady() const;
  double actualFrequencyHz() const;

 private:
  int pin_;
  uint8_t angle_ = 90;
  uint16_t pulseUs_ = 1500;
  bool initialized_ = false;
  double actualFrequencyHz_ = 0.0;

  static uint16_t angleToPulse(uint8_t angle);
  static uint32_t pulseToDuty(uint16_t pulseUs);
};
