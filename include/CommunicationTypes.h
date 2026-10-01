#pragma once

#include <stdint.h>

struct CommunicationStats {
  uint32_t telemetryFramesServed = 0;
  uint32_t pingRequests = 0;
  uint32_t wifiRequests = 0;
  uint32_t apiErrors = 0;
};
