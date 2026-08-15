#include "CommunicationManager.h"

CommunicationManager::CommunicationManager(NetworkManager& network, TelemetryManager& telemetry)
    : server_(80), network_(network), telemetry_(telemetry) {}

void CommunicationManager::begin() {
  dashboard_.registerRoutes(server_);
  server_.on("/api/telemetry", HTTP_GET, [this]() { handleTelemetry(); });
  server_.on("/api/ping", HTTP_GET, [this]() { handlePing(); });
  server_.on("/api/command", HTTP_POST, [this]() { handleCommand(); });
  server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/connect", HTTP_POST, [this]() { handleWifiConnect(); });
  server_.on("/api/wifi/disconnect", HTTP_POST, [this]() { handleWifiDisconnect(false); });
  server_.on("/api/wifi/forget", HTTP_POST, [this]() { handleWifiDisconnect(true); });
  server_.onNotFound([this]() { sendApiError(404, "not_found"); });
  server_.begin();
  Serial.println("[Communication] HTTP telemetry and command server started");
}

void CommunicationManager::update() { server_.handleClient(); }

bool CommunicationManager::consumeCommand(NodeCommand& command) {
  if (!commandPending_) return false;
  command = pendingCommand_;
  commandPending_ = false;
  return true;
}

void CommunicationManager::acknowledgeCommand(uint32_t commandId, bool applied, const String& detail) {
  if (commandId != stats_.lastCommandId) return;
  stats_.lastCommandAck = applied ? "APPLIED" : "REJECTED";
  if (!detail.isEmpty()) stats_.lastCommandAck += String(":") + detail;
  stats_.lastCommandAppliedMs = millis();
}

const CommunicationStats& CommunicationManager::stats() const { return stats_; }

void CommunicationManager::handleTelemetry() {
  ++stats_.telemetryFramesServed;
  server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server_.send(200, "application/json", telemetry_.buildJson(stats_));
}

void CommunicationManager::handlePing() {
  const String body = String("{\"ok\":true,\"node_ms\":") + millis() +
                      ",\"telemetry_seq\":" + telemetry_.sequence() + "}";
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", body);
}

void CommunicationManager::handleCommand() {
  if (!server_.hasArg("action")) {
    sendApiError(400, "missing_action");
    return;
  }
  String action = server_.arg("action");
  action.trim();
  action.toUpperCase();
  const NodeCommandType type = parseCommand(action);
  if (type == NodeCommandType::None) {
    sendApiError(400, "invalid_action");
    return;
  }
  if (commandPending_) {
    sendApiError(409, "command_queue_busy");
    return;
  }

  pendingCommand_.id = nextCommandId_++;
  pendingCommand_.type = type;
  pendingCommand_.name = action;
  pendingCommand_.receivedMs = millis();
  commandPending_ = true;
  ++stats_.commandsReceived;
  stats_.lastCommandId = pendingCommand_.id;
  stats_.lastCommand = action;
  stats_.lastCommandAck = "ACCEPTED";
  stats_.lastCommandReceivedMs = pendingCommand_.receivedMs;
  const String body = String("{\"ok\":true,\"command_id\":") + pendingCommand_.id +
                      ",\"action\":\"" + action + "\",\"ack\":\"ACCEPTED\",\"node_ms\":" +
                      millis() + "}";
  server_.send(202, "application/json", body);
}

void CommunicationManager::handleWifiScan() {
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", network_.scanJson());
}

void CommunicationManager::handleWifiConnect() {
  if (!server_.hasArg("ssid")) {
    sendApiError(400, "missing_ssid");
    return;
  }
  const String password = server_.hasArg("password") ? server_.arg("password") : "";
  if (!network_.connectSta(server_.arg("ssid"), password)) {
    sendApiError(400, "invalid_credentials_format");
    return;
  }
  server_.send(202, "application/json", "{\"ok\":true,\"status\":\"CONNECTING\"}");
}

void CommunicationManager::handleWifiDisconnect(bool forget) {
  network_.disconnectSta(forget);
  server_.send(200, "application/json", forget
      ? "{\"ok\":true,\"status\":\"FORGOTTEN\"}"
      : "{\"ok\":true,\"status\":\"DISCONNECTED\"}");
}

void CommunicationManager::sendApiError(int status, const String& code) {
  ++stats_.apiErrors;
  server_.send(status, "application/json", String("{\"ok\":false,\"error\":\"") + code + "\"}");
}

NodeCommandType CommunicationManager::parseCommand(const String& action) {
  if (action == "RADAR_CONTINUOUS") return NodeCommandType::RadarContinuous;
  if (action == "RADAR_MANUAL") return NodeCommandType::RadarManual;
  if (action == "RADAR_START") return NodeCommandType::RadarStart;
  if (action == "RADAR_PAUSE") return NodeCommandType::RadarPause;
  if (action == "LOOK_LEFT") return NodeCommandType::LookLeft;
  if (action == "LOOK_FRONT") return NodeCommandType::LookFront;
  if (action == "LOOK_RIGHT") return NodeCommandType::LookRight;
  if (action == "RADAR_SCAN") return NodeCommandType::RadarScan;
  return NodeCommandType::None;
}
