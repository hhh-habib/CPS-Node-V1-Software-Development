#pragma once

#include <WebServer.h>
#include "CommunicationTypes.h"
#include "NetworkManager.h"
#include "TelemetryManager.h"
#include "WebDashboard.h"

class CommunicationManager {
 public:
  CommunicationManager(NetworkManager& network, TelemetryManager& telemetry);
  void begin();
  void update();
  const CommunicationStats& stats() const;

 private:
  WebServer server_;
  WebDashboard dashboard_;
  NetworkManager& network_;
  TelemetryManager& telemetry_;
  CommunicationStats stats_;

  void handleTelemetry();
  void handlePing();
  void handleWifiScan();
  void handleWifiConnect();
  void handleWifiDisconnect(bool forget);
  void sendApiError(int status, const String& code);
};
