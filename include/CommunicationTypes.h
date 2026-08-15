#pragma once

#include <Arduino.h>

enum class NodeCommandType : uint8_t {
  None,
  RadarContinuous,
  RadarManual,
  RadarStart,
  RadarPause,
  LookLeft,
  LookFront,
  LookRight,
  RadarScan
};

struct NodeCommand {
  uint32_t id = 0;
  NodeCommandType type = NodeCommandType::None;
  String name;
  uint32_t receivedMs = 0;
};

struct CommunicationStats {
  uint32_t telemetryFramesServed = 0;
  uint32_t commandsReceived = 0;
  uint32_t apiErrors = 0;
  uint32_t lastCommandId = 0;
  String lastCommand = "NONE";
  String lastCommandAck = "NONE";
  uint32_t lastCommandReceivedMs = 0;
  uint32_t lastCommandAppliedMs = 0;
};
