#pragma once

#include <RF24.h>
#include "RadioTypes.h"

class RadioManager {
 public:
  RadioManager();
  bool begin();
  void update();
  bool send(const RadioPacket& packet);
  const RadioSnapshot& snapshot() const;
  const char* hardwareStateName() const;
  const char* peerStateName() const;
  const char* dataRateName() const;
  const char* paLevelName() const;
  const char* lastPacketTypeName() const;
  const char* lastSourceName() const;
  const char* lastError() const;

 private:
  RF24 radio_;
  RadioSnapshot snapshot_;
  uint32_t lastHealthCheckMs_ = 0;
  const char* lastError_ = "NOT_INITIALIZED";

  bool initializeRadio();
  void markUnavailable(const char* reason);
  void recordPacketMetadata(const uint8_t* payload, uint8_t length);
};
