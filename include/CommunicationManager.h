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
  bool consumeCommand(NodeCommand& command);
  void acknowledgeCommand(uint32_t commandId, bool applied, const String& detail = "");
  const CommunicationStats& stats() const;

 private:
  WebServer server_;
  WebDashboard dashboard_;
  NetworkManager& network_;
  TelemetryManager& telemetry_;
  CommunicationStats stats_;
  NodeCommand pendingCommand_;
  bool commandPending_ = false;
  uint32_t nextCommandId_ = 1;

  void handleTelemetry();
  void handlePing();
  void handleCommand();
  void handleWifiScan();
  void handleWifiConnect();
  void handleWifiDisconnect(bool forget);
  void sendApiError(int status, const String& code);
  static NodeCommandType parseCommand(const String& action);
};
