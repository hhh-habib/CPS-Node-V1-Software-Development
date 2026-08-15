#include "NetworkManager.h"

#include <ESPmDNS.h>
#include "NodeConfig.h"

void NetworkManager::begin() {
  loadCredentials();
  WiFi.persistent(false);
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(NodeConfig::HOSTNAME);
  WiFi.softAP(NodeConfig::AP_SSID, NodeConfig::AP_PASSWORD);
  if (staConfigured_) beginAssociation();

  Serial.printf("[Network] Soft AP %s at %s\n", NodeConfig::AP_SSID, apIp().c_str());
}

void NetworkManager::update() {
  updateMdns();
  if (!staConfigured_ || !reconnectEnabled_ || WiFi.status() == WL_CONNECTED) {
    associationActive_ = false;
    return;
  }
  const uint32_t nowMs = millis();
  if (lastConnectAttemptMs_ == 0 || nowMs - lastConnectAttemptMs_ >= NodeConfig::WIFI_RETRY_INTERVAL_MS) {
    beginAssociation();
  }
}

bool NetworkManager::connectSta(const String& ssid, const String& password) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (cleanSsid.isEmpty() || cleanSsid.length() > 32 || password.length() > 64) return false;
  const bool reuseStoredPassword = cleanSsid == staSsid_ && password.isEmpty();
  staSsid_ = cleanSsid;
  if (!reuseStoredPassword) staPassword_ = password;
  staConfigured_ = true;
  reconnectEnabled_ = true;
  preferences_.begin("node-wifi", false);
  preferences_.putString("ssid", staSsid_);
  preferences_.putString("password", staPassword_);
  preferences_.end();
  WiFi.disconnect(false, false);
  beginAssociation();
  return true;
}

void NetworkManager::disconnectSta(bool forgetCredentials) {
  if (forgetCredentials) {
    preferences_.begin("node-wifi", false);
    preferences_.clear();
    preferences_.end();
    staSsid_ = "";
    staPassword_ = "";
    staConfigured_ = false;
  }
  WiFi.disconnect(false, forgetCredentials);
  reconnectEnabled_ = false;
  associationActive_ = false;
  lastConnectAttemptMs_ = forgetCredentials ? 0 : millis();
  if (mdnsActive_) {
    MDNS.end();
    mdnsActive_ = false;
  }
}

String NetworkManager::scanJson() {
  int result = WiFi.scanComplete();
  if (!scanActive_) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true, true);
    scanActive_ = true;
    return "{\"running\":true,\"networks\":[]}";
  }
  if (result == WIFI_SCAN_RUNNING) return "{\"running\":true,\"networks\":[]}";
  if (result < 0) {
    scanActive_ = false;
    return "{\"running\":false,\"error\":\"scan_failed\",\"networks\":[]}";
  }

  String json;
  json.reserve(128 + result * 80);
  json = "{\"running\":false,\"networks\":[";
  for (int i = 0; i < result; ++i) {
    if (i) json += ',';
    json += "{\"ssid\":\"" + jsonEscape(WiFi.SSID(i)) + "\",\"rssi\":" + String(WiFi.RSSI(i));
    json += ",\"channel\":" + String(WiFi.channel(i));
    json += ",\"secure\":";
    json += WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "false" : "true";
    json += '}';
  }
  json += "]}";
  WiFi.scanDelete();
  scanActive_ = false;
  return json;
}

bool NetworkManager::staConfigured() const { return staConfigured_; }
bool NetworkManager::staConnected() const { return WiFi.status() == WL_CONNECTED; }
const String& NetworkManager::staSsid() const { return staSsid_; }
String NetworkManager::staIp() const { return staConnected() ? WiFi.localIP().toString() : "0.0.0.0"; }
String NetworkManager::apIp() const { return WiFi.softAPIP().toString(); }
int NetworkManager::rssi() const { return staConnected() ? WiFi.RSSI() : 0; }
int NetworkManager::channel() const { return staConnected() ? WiFi.channel() : 0; }
uint8_t NetworkManager::apClients() const { return static_cast<uint8_t>(WiFi.softAPgetStationNum()); }
bool NetworkManager::mdnsActive() const { return mdnsActive_ && staConnected(); }
String NetworkManager::mdnsUrl() const { return mdnsActive() ? String("http://") + NodeConfig::HOSTNAME + ".local/" : ""; }

String NetworkManager::staStatusName() const {
  if (!staConfigured_) return "NOT_CONFIGURED";
  switch (WiFi.status()) {
    case WL_CONNECTED: return "CONNECTED";
    case WL_CONNECT_FAILED: return "AUTH_FAILED";
    case WL_NO_SSID_AVAIL: return "NO_AP";
    case WL_IDLE_STATUS: return associationActive_ ? "CONNECTING" : "DISCONNECTED";
    default: return associationActive_ ? "CONNECTING" : "DISCONNECTED";
  }
}

int NetworkManager::linkQualityPercent() const {
  if (!staConnected()) return 0;
  const int value = 2 * (rssi() + 100);
  return constrain(value, 0, 100);
}

const char* NetworkManager::linkQualityLabel() const {
  const int quality = linkQualityPercent();
  if (!staConnected()) return "UNAVAILABLE";
  if (quality >= 80) return "EXCELLENT";
  if (quality >= 60) return "GOOD";
  if (quality >= 40) return "FAIR";
  return "WEAK";
}

void NetworkManager::loadCredentials() {
  preferences_.begin("node-wifi", true);
  staSsid_ = preferences_.getString("ssid", "");
  staPassword_ = preferences_.getString("password", "");
  preferences_.end();
  staConfigured_ = !staSsid_.isEmpty();
}

void NetworkManager::beginAssociation() {
  if (!staConfigured_) return;
  WiFi.begin(staSsid_.c_str(), staPassword_.c_str());
  associationActive_ = true;
  lastConnectAttemptMs_ = millis();
  Serial.printf("[Network] Connecting STA to %s\n", staSsid_.c_str());
}

void NetworkManager::updateMdns() {
  if (!staConnected()) {
    if (mdnsActive_) MDNS.end();
    mdnsActive_ = false;
    return;
  }
  const uint32_t nowMs = millis();
  if (!mdnsActive_ && (lastMdnsAttemptMs_ == 0 || nowMs - lastMdnsAttemptMs_ >= 5000)) {
    lastMdnsAttemptMs_ = nowMs;
    mdnsActive_ = MDNS.begin(NodeConfig::HOSTNAME);
    if (mdnsActive_) MDNS.addService("http", "tcp", 80);
  }
}

String NetworkManager::jsonEscape(const String& value) {
  String result;
  result.reserve(value.length() + 4);
  for (size_t i = 0; i < value.length(); ++i) {
    const char c = value.charAt(i);
    if (c == '"' || c == '\\') result += '\\';
    if (static_cast<uint8_t>(c) >= 0x20) result += c;
  }
  return result;
}
