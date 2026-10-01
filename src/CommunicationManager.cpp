#include "CommunicationManager.h"
#include "NodeConfig.h"

CommunicationManager::CommunicationManager(NetworkManager& network, TelemetryManager& telemetry)
    : server_(80), network_(network), telemetry_(telemetry) {}

void CommunicationManager::begin() {
  dashboard_.registerRoutes(server_);
  server_.on("/api/telemetry", HTTP_GET, [this]() { handleTelemetry(); });
  server_.on("/api/ping", HTTP_GET, [this]() { handlePing(); });
  server_.on("/api/wifi/scan", HTTP_GET, [this]() { handleWifiScan(); });
  server_.on("/api/wifi/connect", HTTP_POST, [this]() { handleWifiConnect(); });
  server_.on("/api/wifi/disconnect", HTTP_POST, [this]() { handleWifiDisconnect(false); });
  server_.on("/api/wifi/forget", HTTP_POST, [this]() { handleWifiDisconnect(true); });
  server_.onNotFound([this]() { sendApiError(404, "not_found"); });
  server_.begin();
  Serial.println("[Communication] HTTP telemetry server started");
}

void CommunicationManager::update() { server_.handleClient(); }

const CommunicationStats& CommunicationManager::stats() const { return stats_; }

void CommunicationManager::handleTelemetry() {
  ++stats_.telemetryFramesServed;
  server_.sendHeader("Access-Control-Allow-Origin", "*");
  server_.sendHeader("Cache-Control", "no-store, no-cache, must-revalidate");
  server_.send(200, "application/json", telemetry_.buildJson(stats_));
}

void CommunicationManager::handlePing() {
  ++stats_.pingRequests;
  const String body = String("{\"ok\":true,\"node_id\":\"") + NodeConfig::NODE_ID +
                      "\",\"node_ms\":" + millis() +
                      ",\"telemetry_seq\":" + telemetry_.sequence() +
                      ",\"telemetry_age_ms\":" + telemetry_.frameAgeMs() + "}";
  server_.sendHeader("Access-Control-Allow-Origin", "*");
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", body);
}

void CommunicationManager::handleWifiScan() {
  ++stats_.wifiRequests;
  server_.sendHeader("Cache-Control", "no-store");
  server_.send(200, "application/json", network_.scanJson());
}

void CommunicationManager::handleWifiConnect() {
  ++stats_.wifiRequests;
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
  ++stats_.wifiRequests;
  network_.disconnectSta(forget);
  if (forget && String(network_.lastError()) == "FORGET_SAVE_FAILED") {
    sendApiError(500, "forget_save_failed");
    return;
  }
  server_.send(200, "application/json", forget
      ? "{\"ok\":true,\"status\":\"FORGOTTEN\"}"
      : "{\"ok\":true,\"status\":\"DISCONNECTED\"}");
}

void CommunicationManager::sendApiError(int status, const String& code) {
  ++stats_.apiErrors;
  server_.send(status, "application/json", String("{\"ok\":false,\"error\":\"") + code + "\"}");
}
