#include "RadarManager.h"

#include "PinConfig.h"

RadarManager* RadarManager::activeInstance_ = nullptr;

RadarManager::RadarManager() : servo_(PinConfig::SERVO) {}

bool RadarManager::begin() {
  pinMode(PinConfig::ULTRASONIC_TRIG, OUTPUT);
  pinMode(PinConfig::ULTRASONIC_ECHO, INPUT);
  digitalWrite(PinConfig::ULTRASONIC_TRIG, LOW);
  activeInstance_ = this;
  attachInterrupt(digitalPinToInterrupt(PinConfig::ULTRASONIC_ECHO), echoInterrupt, CHANGE);
  snapshot_.servoReady = servo_.begin();
  snapshot_.angle = servo_.logicalAngle();
  snapshot_.mode = RadarMode::Continuous;
  snapshot_.running = snapshot_.servoReady;
  snapshot_.direction = snapshot_.servoReady ? RadarDirection::Right : RadarDirection::Stationary;
  lastStepMs_ = millis();
  return snapshot_.servoReady;
}

void RadarManager::update() {
  const uint32_t nowMs = millis();
  advanceMeasurement(micros());
  if (!snapshot_.servoReady) {
    snapshot_.running = false;
    snapshot_.direction = RadarDirection::Stationary;
    manualMeasurementPending_ = false;
    return;
  }
  if (snapshot_.mode == RadarMode::Continuous) {
    updateSweep(nowMs);
  } else {
    updateManual(nowMs);
  }
}

bool RadarManager::setMode(RadarMode mode) {
  snapshot_.mode = mode;
  manualMeasurementPending_ = false;
  if (mode == RadarMode::Continuous) {
    if (!snapshot_.servoReady) {
      snapshot_.running = false;
      snapshot_.direction = RadarDirection::Stationary;
      return false;
    }
    snapshot_.running = true;
    snapshot_.direction = snapshot_.angle >= 180 ? RadarDirection::Left : RadarDirection::Right;
    lastStepMs_ = millis();
    lastSampleAngle_ = 255;
  } else {
    snapshot_.running = false;
    snapshot_.direction = RadarDirection::Stationary;
  }
  return true;
}

bool RadarManager::startContinuous() {
  return setMode(RadarMode::Continuous);
}

bool RadarManager::pauseContinuous() {
  if (snapshot_.mode == RadarMode::Continuous) {
    snapshot_.running = false;
    snapshot_.direction = RadarDirection::Stationary;
  }
  return true;
}

bool RadarManager::lookLeft() { return moveManual(0); }
bool RadarManager::lookFront() { return moveManual(90); }
bool RadarManager::lookRight() { return moveManual(180); }

bool RadarManager::requestManualScan() {
  if (!snapshot_.servoReady) return false;
  if (snapshot_.mode != RadarMode::Manual) {
    if (!setMode(RadarMode::Manual)) return false;
  }
  manualMeasurementPending_ = true;
  manualReadyMs_ = millis() + 20;
  return true;
}

const RadarSnapshot& RadarManager::snapshot() const { return snapshot_; }
size_t RadarManager::detectionCount() const { return detectionCount_; }

const RadarDetection& RadarManager::detectionAt(size_t chronologicalIndex) const {
  const size_t oldest = (detectionHead_ + NodeConfig::RADAR_DETECTION_CAPACITY - detectionCount_) %
                        NodeConfig::RADAR_DETECTION_CAPACITY;
  return detections_[(oldest + chronologicalIndex) % NodeConfig::RADAR_DETECTION_CAPACITY];
}

const char* RadarManager::modeName() const {
  return snapshot_.mode == RadarMode::Continuous ? "CONTINUOUS" : "MANUAL";
}

const char* RadarManager::directionName() const {
  if (!snapshot_.running || snapshot_.direction == RadarDirection::Stationary) return "STATIONARY";
  return snapshot_.direction == RadarDirection::Right ? "LEFT_TO_RIGHT" : "RIGHT_TO_LEFT";
}

const char* RadarManager::ultrasonicStatusName() const {
  switch (snapshot_.ultrasonicStatus) {
    case UltrasonicStatus::Valid: return "VALID";
    case UltrasonicStatus::NoEcho: return "NO_ECHO";
    case UltrasonicStatus::OutOfRange: return "OUT_OF_RANGE";
    case UltrasonicStatus::Fault: return "FAULT";
  }
  return "FAULT";
}

void RadarManager::updateSweep(uint32_t nowMs) {
  if (!snapshot_.servoReady || !snapshot_.running) return;

  if (nowMs - lastStepMs_ >= NodeConfig::RADAR_STEP_INTERVAL_MS) {
    lastStepMs_ = nowMs;
    int nextAngle = static_cast<int>(snapshot_.angle) +
                    static_cast<int>(snapshot_.direction) * NodeConfig::RADAR_STEP_DEGREES;
    RadarDirection nextDirection = snapshot_.direction;
    if (nextAngle >= 180) {
      nextAngle = 180;
      nextDirection = RadarDirection::Left;
    } else if (nextAngle <= 0) {
      nextAngle = 0;
      nextDirection = RadarDirection::Right;
    }
    if (!servo_.writeLogicalAngle(static_cast<uint8_t>(nextAngle))) {
      setServoFault();
      return;
    }
    snapshot_.angle = static_cast<uint8_t>(nextAngle);
    snapshot_.direction = nextDirection;
  }

  if (echoState_ == EchoState::Idle && measurementDue(nowMs)) {
    beginMeasurement(nowMs);
  }
}

void RadarManager::updateManual(uint32_t nowMs) {
  if (!snapshot_.servoReady || echoState_ != EchoState::Idle) return;

  if (manualMeasurementPending_) {
    if (static_cast<int32_t>(nowMs - manualReadyMs_) < 0 ||
        nowMs - lastMeasurementStartedMs_ < NodeConfig::ULTRASONIC_MIN_INTERVAL_MS) return;
    manualMeasurementPending_ = false;
    beginMeasurement(nowMs);
    return;
  }

  if (nowMs - lastMeasurementStartedMs_ >= NodeConfig::RADAR_MANUAL_SAMPLE_INTERVAL_MS) {
    beginMeasurement(nowMs);
  }
}

bool RadarManager::measurementDue(uint32_t nowMs) const {
  if (nowMs - lastMeasurementStartedMs_ < NodeConfig::ULTRASONIC_MIN_INTERVAL_MS) return false;
  if (lastSampleAngle_ == 255) return true;
  return abs(static_cast<int>(snapshot_.angle) - static_cast<int>(lastSampleAngle_)) >=
         NodeConfig::RADAR_SAMPLE_ANGLE_STEP;
}

void RadarManager::beginMeasurement(uint32_t nowMs) {
  if (echoState_ != EchoState::Idle) return;
  measurementAngle_ = snapshot_.angle;
  lastSampleAngle_ = measurementAngle_;
  lastMeasurementStartedMs_ = nowMs;

  portENTER_CRITICAL(&echoMux_);
  echoRiseCaptured_ = false;
  echoFallCaptured_ = false;
  echoRiseUs_ = 0;
  echoFallUs_ = 0;
  portEXIT_CRITICAL(&echoMux_);

  // A deterministic ~13 us pulse is preferable to scheduling microsecond edges
  // through the cooperative main loop. Echo acquisition remains asynchronous.
  digitalWrite(PinConfig::ULTRASONIC_TRIG, LOW);
  delayMicroseconds(3);
  digitalWrite(PinConfig::ULTRASONIC_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PinConfig::ULTRASONIC_TRIG, LOW);

  echoWaitStartedUs_ = micros();
  portENTER_CRITICAL(&echoMux_);
  echoState_ = EchoState::Waiting;
  portEXIT_CRITICAL(&echoMux_);
}

void RadarManager::advanceMeasurement(uint32_t nowUs) {
  bool riseCaptured;
  bool fallCaptured;
  uint32_t riseUs;
  uint32_t fallUs;
  EchoState state;
  portENTER_CRITICAL(&echoMux_);
  state = echoState_;
  riseCaptured = echoRiseCaptured_;
  fallCaptured = echoFallCaptured_;
  riseUs = echoRiseUs_;
  fallUs = echoFallUs_;
  portEXIT_CRITICAL(&echoMux_);

  if (state != EchoState::Waiting) return;
  if (riseCaptured && fallCaptured) {
    const uint32_t durationUs = fallUs - riseUs;
    const float distance = durationUs * 0.0343f * 0.5f;
    if (distance >= NodeConfig::RADAR_MIN_DISTANCE_CM &&
        distance <= NodeConfig::RADAR_MAX_DISTANCE_CM) {
      finishMeasurement(UltrasonicStatus::Valid, distance);
    } else {
      finishMeasurement(UltrasonicStatus::OutOfRange, NAN);
    }
  } else if (nowUs - echoWaitStartedUs_ >= NodeConfig::ULTRASONIC_ECHO_TIMEOUT_US) {
    finishMeasurement(riseCaptured ? UltrasonicStatus::Fault : UltrasonicStatus::NoEcho, NAN);
  }
}

void RadarManager::finishMeasurement(UltrasonicStatus status, float distanceCm) {
  snapshot_.distanceCm = distanceCm;
  snapshot_.distanceValid = status == UltrasonicStatus::Valid;
  snapshot_.ultrasonicStatus = status;
  snapshot_.sampleAngle = measurementAngle_;
  snapshot_.sampleUpdatedMs = millis();
  ++snapshot_.sampleSequence;
  portENTER_CRITICAL(&echoMux_);
  echoState_ = EchoState::Idle;
  portEXIT_CRITICAL(&echoMux_);
  if (snapshot_.distanceValid) {
    addDetection(measurementAngle_, distanceCm, snapshot_.sampleUpdatedMs);
  }
}

void RadarManager::addDetection(uint8_t angle, float distanceCm, uint32_t measuredMs) {
  RadarDetection& detection = detections_[detectionHead_];
  detection.angle = angle;
  detection.distanceCm = distanceCm;
  detection.measuredMs = measuredMs;
  detectionHead_ = (detectionHead_ + 1) % NodeConfig::RADAR_DETECTION_CAPACITY;
  if (detectionCount_ < NodeConfig::RADAR_DETECTION_CAPACITY) ++detectionCount_;
}

bool RadarManager::moveManual(uint8_t angle) {
  if (!snapshot_.servoReady) return false;
  if (snapshot_.mode != RadarMode::Manual && !setMode(RadarMode::Manual)) return false;
  if (!servo_.writeLogicalAngle(angle)) {
    setServoFault();
    return false;
  }
  snapshot_.angle = angle;
  snapshot_.direction = RadarDirection::Stationary;
  manualMeasurementPending_ = true;
  manualReadyMs_ = millis() + NodeConfig::RADAR_MANUAL_SETTLE_MS;
  return true;
}

void RadarManager::setServoFault() {
  snapshot_.servoReady = false;
  snapshot_.running = false;
  snapshot_.direction = RadarDirection::Stationary;
  manualMeasurementPending_ = false;
}

void IRAM_ATTR RadarManager::echoInterrupt() {
  if (activeInstance_ != nullptr) activeInstance_->handleEchoInterrupt();
}

void IRAM_ATTR RadarManager::handleEchoInterrupt() {
  const uint32_t nowUs = micros();
  const bool echoHigh = digitalRead(PinConfig::ULTRASONIC_ECHO) == HIGH;
  portENTER_CRITICAL_ISR(&echoMux_);
  if (echoState_ != EchoState::Waiting) {
    portEXIT_CRITICAL_ISR(&echoMux_);
    return;
  }
  if (echoHigh) {
    echoRiseUs_ = nowUs;
    echoRiseCaptured_ = true;
    echoFallCaptured_ = false;
  } else if (echoRiseCaptured_) {
    echoFallUs_ = nowUs;
    echoFallCaptured_ = true;
  }
  portEXIT_CRITICAL_ISR(&echoMux_);
}
