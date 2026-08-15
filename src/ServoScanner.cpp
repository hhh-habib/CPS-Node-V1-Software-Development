#include "ServoScanner.h"

#include "NodeConfig.h"

ServoScanner::ServoScanner(int pin) : pin_(pin) {}

bool ServoScanner::begin() {
  initialized_ = false;
  actualFrequencyHz_ = ledcSetup(NodeConfig::SERVO_LEDC_CHANNEL,
                                  NodeConfig::SERVO_FREQUENCY_HZ,
                                  NodeConfig::SERVO_LEDC_RESOLUTION_BITS);
  const bool frequencyValid = actualFrequencyHz_ > 0.0 &&
      fabs(actualFrequencyHz_ - NodeConfig::SERVO_FREQUENCY_HZ) <=
          NodeConfig::SERVO_FREQUENCY_TOLERANCE_HZ;
  if (frequencyValid) {
    ledcAttachPin(pin_, NodeConfig::SERVO_LEDC_CHANNEL);
    initialized_ = true;
    writeLogicalAngle(90);
  }

  Serial.printf("[Radar] Servo PWM: %s\n", initialized_ ? "READY" : "FAILED");
  Serial.printf("Frequency: %.2f Hz\n", actualFrequencyHz_);
  Serial.printf("Resolution: %u bit\n", NodeConfig::SERVO_LEDC_RESOLUTION_BITS);
  Serial.printf("GPIO: %d\n", pin_);
  Serial.printf("Center pulse: %u us\n", NodeConfig::SERVO_FRONT_US);
  return initialized_;
}

bool ServoScanner::writeLogicalAngle(uint8_t logicalAngle) {
  if (!initialized_) return false;
  angle_ = constrain(logicalAngle, 0, 180);
  pulseUs_ = angleToPulse(angle_);
  ledcWrite(NodeConfig::SERVO_LEDC_CHANNEL, pulseToDuty(pulseUs_));
  return true;
}

uint8_t ServoScanner::logicalAngle() const { return angle_; }
uint16_t ServoScanner::pulseWidthUs() const { return pulseUs_; }
bool ServoScanner::isReady() const { return initialized_; }
double ServoScanner::actualFrequencyHz() const { return actualFrequencyHz_; }

uint16_t ServoScanner::angleToPulse(uint8_t angle) {
  return static_cast<uint16_t>(map(angle, 0, 180,
                                   NodeConfig::SERVO_LEFT_US,
                                   NodeConfig::SERVO_RIGHT_US));
}

uint32_t ServoScanner::pulseToDuty(uint16_t pulseUs) {
  constexpr uint32_t maxDuty = (1UL << NodeConfig::SERVO_LEDC_RESOLUTION_BITS) - 1UL;
  constexpr uint32_t periodUs = 1000000UL / NodeConfig::SERVO_FREQUENCY_HZ;
  return (static_cast<uint32_t>(pulseUs) * maxDuty + periodUs / 2UL) / periodUs;
}
