#pragma once

#include <Arduino.h>
#include "NodeConfig.h"
#include "ServoScanner.h"

enum class RadarMode : uint8_t { Continuous, Manual };
enum class RadarDirection : int8_t { Left = -1, Stationary = 0, Right = 1 };
enum class UltrasonicStatus : uint8_t { Valid, NoEcho, OutOfRange, Fault };

struct RadarDetection {
  uint8_t angle = 90;
  float distanceCm = 0.0f;
  uint32_t measuredMs = 0;
};

struct RadarSnapshot {
  RadarMode mode = RadarMode::Continuous;
  bool running = false;
  bool servoReady = false;
  uint8_t angle = 90;
  uint8_t sampleAngle = 90;
  RadarDirection direction = RadarDirection::Stationary;
  float distanceCm = NAN;
  bool distanceValid = false;
  UltrasonicStatus ultrasonicStatus = UltrasonicStatus::NoEcho;
  uint32_t sampleSequence = 0;
  uint32_t sampleUpdatedMs = 0;
};

class RadarManager {
 public:
  RadarManager();
  bool begin();
  void update();

  bool setMode(RadarMode mode);
  bool startContinuous();
  bool pauseContinuous();
  bool lookLeft();
  bool lookFront();
  bool lookRight();
  bool requestManualScan();

  const RadarSnapshot& snapshot() const;
  size_t detectionCount() const;
  const RadarDetection& detectionAt(size_t chronologicalIndex) const;
  const char* modeName() const;
  const char* directionName() const;
  const char* ultrasonicStatusName() const;

 private:
  enum class EchoState : uint8_t { Idle, Waiting };

  ServoScanner servo_;
  RadarSnapshot snapshot_;
  volatile EchoState echoState_ = EchoState::Idle;
  volatile bool echoRiseCaptured_ = false;
  volatile bool echoFallCaptured_ = false;
  volatile uint32_t echoRiseUs_ = 0;
  volatile uint32_t echoFallUs_ = 0;
  portMUX_TYPE echoMux_ = portMUX_INITIALIZER_UNLOCKED;
  uint32_t echoWaitStartedUs_ = 0;
  uint32_t lastMeasurementStartedMs_ = 0;
  uint32_t lastStepMs_ = 0;
  uint8_t lastSampleAngle_ = 255;
  uint8_t measurementAngle_ = 90;
  bool manualMeasurementPending_ = false;
  uint32_t manualReadyMs_ = 0;
  RadarDetection detections_[NodeConfig::RADAR_DETECTION_CAPACITY] = {};
  size_t detectionHead_ = 0;
  size_t detectionCount_ = 0;
  static RadarManager* activeInstance_;

  void updateSweep(uint32_t nowMs);
  void updateManual(uint32_t nowMs);
  bool measurementDue(uint32_t nowMs) const;
  void beginMeasurement(uint32_t nowMs);
  void advanceMeasurement(uint32_t nowUs);
  void finishMeasurement(UltrasonicStatus status, float distanceCm);
  void addDetection(uint8_t angle, float distanceCm, uint32_t measuredMs);
  bool moveManual(uint8_t angle);
  void setServoFault();
  static void IRAM_ATTR echoInterrupt();
  void IRAM_ATTR handleEchoInterrupt();
};
