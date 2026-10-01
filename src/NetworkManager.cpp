#include "NetworkManager.h"

#include <ESPmDNS.h>
#include <esp_wifi.h>
#include <string.h>
#include "NodeConfig.h"

void NetworkManager::begin() {
  loadCredentials();
  WiFi.persistent(false);
  WiFi.setAutoReconnect(false); // This manager owns bounded recovery policy.
  WiFi.mode(WIFI_AP_STA);
  WiFi.setHostname(NodeConfig::HOSTNAME);
  const IPAddress apAddress(NodeConfig::AP_IP[0], NodeConfig::AP_IP[1],
                            NodeConfig::AP_IP[2], NodeConfig::AP_IP[3]);
  const IPAddress apGateway(NodeConfig::AP_GATEWAY[0], NodeConfig::AP_GATEWAY[1],
                            NodeConfig::AP_GATEWAY[2], NodeConfig::AP_GATEWAY[3]);
  const IPAddress apSubnet(NodeConfig::AP_SUBNET[0], NodeConfig::AP_SUBNET[1],
                           NodeConfig::AP_SUBNET[2], NodeConfig::AP_SUBNET[3]);
  if (!WiFi.softAPConfig(apAddress, apGateway, apSubnet)) {
    Serial.println("[Network] ERROR: central Soft AP address configuration failed");
  }
  apStarted_ = WiFi.softAP(NodeConfig::AP_SSID, NodeConfig::AP_PASSWORD,
                          NodeConfig::AP_WIFI_CHANNEL);
  if (!apStarted_) {
    Serial.println("[Network] ERROR: central Soft AP startup failed");
  }

  WiFi.setSleep(false);
  wifi_ps_type_t sleepMode = WIFI_PS_MIN_MODEM;
  if (esp_wifi_get_ps(&sleepMode) != ESP_OK || sleepMode != WIFI_PS_NONE) {
    Serial.println("[Network] ERROR: WiFi sleep disable failed");
  }

  if (!WiFi.setTxPower(WIFI_POWER_19_5dBm)) {
    Serial.println("[Network] ERROR: WiFi TX power configuration failed");
  }

  if (esp_wifi_set_bandwidth(WIFI_IF_AP, WIFI_BW_HT20) != ESP_OK) {
    Serial.println("[Network] ERROR: Soft AP 20 MHz bandwidth configuration failed");
  }

  if (staConfigured_) beginAssociation();

  Serial.printf("[Network] Soft AP %s at %s, channel=%u, TX=19.5 dBm, sleep=OFF, bandwidth=20 MHz\n",
                NodeConfig::AP_SSID, apIp().c_str(), NodeConfig::AP_WIFI_CHANNEL);
}

void NetworkManager::update() {
  updateMdns();
  const uint32_t nowMs = millis();
  if (staConnected()) {
    associationActive_ = false;
    staEverConnected_ = true;
    if (candidateActive_) {
      if (!candidateConfirming_) {
        candidateConfirming_ = true;
        candidateConnectedMs_ = nowMs;
      }
      if (nowMs - candidateConnectedMs_ >= NodeConfig::WIFI_CANDIDATE_CONFIRM_MS) {
        promoteCandidate();
      }
    }
    return;
  }
  candidateConfirming_ = false; // A lost association or DHCP address resets confirmation.
  if (candidateActive_) {
    if (WiFi.status() == WL_CONNECT_FAILED) failCandidate("AUTH_FAILED");
    else if (nowMs - candidateStartedMs_ >= NodeConfig::WIFI_CANDIDATE_TIMEOUT_MS) {
      failCandidate(WiFi.status() == WL_NO_SSID_AVAIL ? "NO_AP" : "CANDIDATE_TIMEOUT");
    }
    return;
  }
  if (!staConfigured_ || !reconnectEnabled_) {
    associationActive_ = false;
    return;
  }
  if (nowMs - lastConnectAttemptMs_ >= NodeConfig::WIFI_RETRY_INTERVAL_MS) {
    beginAssociation();
  }
}

bool NetworkManager::connectSta(const String& ssid, const String& password) {
  String cleanSsid = ssid;
  cleanSsid.trim();
  if (cleanSsid.isEmpty() || cleanSsid.length() > 32 || password.length() > 64) return false;
  const bool reuseStoredPassword = lkgAvailable_ && cleanSsid == lkgSsid_ && password.isEmpty();
  staSsid_ = cleanSsid;
  staPassword_ = reuseStoredPassword ? lkgPassword_ : password;
  staConfigured_ = true;
  reconnectEnabled_ = true;
  candidateActive_ = true;
  candidateConfirming_ = false;
  candidateStartedMs_ = millis();
  staEverConnected_ = false;
  lastError_ = "NONE";
  stopMdns();
  WiFi.disconnect(false, false);
  beginAssociation();
  return true;
}

void NetworkManager::disconnectSta(bool forgetCredentials) {
  if (forgetCredentials) {
    const bool opened = preferences_.begin("node-wifi", false);
    const bool cleared = opened && preferences_.clear();
    if (opened) preferences_.end();
    lastError_ = cleared ? "NONE" : "FORGET_SAVE_FAILED";
    lkgSsid_ = "";
    lkgPassword_ = "";
    lkgAvailable_ = false;
  }
  restoreLkg(); // Disconnect cancels a candidate but retains saved LKG.
  WiFi.disconnect(false, forgetCredentials);
  reconnectEnabled_ = false;
  associationActive_ = false;
  lastConnectAttemptMs_ = forgetCredentials ? 0 : millis();
  stopMdns();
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
bool NetworkManager::staConnected() const {
  const bool connected = reconnectEnabled_ && staConfigured_ && WiFi.status() == WL_CONNECTED &&
                         static_cast<uint32_t>(WiFi.localIP()) != 0;
  if (!connected || !candidateActive_) return connected;
  // A submit can briefly overlap the previous STA connection. Confirm the actual
  // candidate AP without allocating a WiFi.SSID() String on every loop pass.
  wifi_ap_record_t currentAp = {};
  return esp_wifi_sta_get_ap_info(&currentAp) == ESP_OK &&
         strncmp(reinterpret_cast<const char*>(currentAp.ssid), staSsid_.c_str(), sizeof(currentAp.ssid)) == 0;
}
String NetworkManager::staSsid() const { return staConnected() ? WiFi.SSID() : staSsid_; }
String NetworkManager::staIp() const { return staConnected() ? WiFi.localIP().toString() : "0.0.0.0"; }
String NetworkManager::apIp() const { return WiFi.softAPIP().toString(); }
int NetworkManager::rssi() const { return staConnected() ? WiFi.RSSI() : 0; }
int NetworkManager::channel() const { return staConnected() ? WiFi.channel() : 0; }
uint8_t NetworkManager::apClients() const { return static_cast<uint8_t>(WiFi.softAPgetStationNum()); }
bool NetworkManager::mdnsActive() const { return mdnsActive_ && staConnected(); }
String NetworkManager::mdnsUrl() const { return mdnsActive() ? String("http://") + NodeConfig::HOSTNAME + ".local/" : ""; }
bool NetworkManager::apActive() const {
  return apStarted_ && (WiFi.getMode() & WIFI_AP) && static_cast<uint32_t>(WiFi.softAPIP()) != 0;
}
bool NetworkManager::candidateActive() const { return candidateActive_; }
bool NetworkManager::lastKnownGoodAvailable() const { return lkgAvailable_; }
bool NetworkManager::reconnectEnabled() const { return reconnectEnabled_; }
uint32_t NetworkManager::reconnectCount() const { return reconnectCount_; }
const char* NetworkManager::lastError() const { return lastError_; }

String NetworkManager::staStatusName() const {
  if (!staConfigured_) return "NOT_CONFIGURED";
  if (!reconnectEnabled_) return "DISCONNECTED";
  if (staConnected()) return "CONNECTED";
  switch (WiFi.status()) {
    case WL_CONNECTED: return "CONNECTING"; // No usable DHCP address yet.
    case WL_CONNECT_FAILED: return "AUTH_FAILED";
    case WL_NO_SSID_AVAIL: return "NO_AP";
    default: return associationActive_ ? (staEverConnected_ ? "RECONNECTING" : "CONNECTING") : "DISCONNECTED";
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
  if (preferences_.begin("node-wifi", true)) {
    // Single NVS entry keeps SSID/password promotion atomic. Read old keys on upgrade.
    const String record = preferences_.getString("lkg", "");
    const int separator = record.indexOf(':');
    const int ssidLength = record.substring(0, separator < 0 ? 0 : separator).toInt();
    if (separator > 0 && separator <= 2 && ssidLength > 0 && ssidLength <= 32 &&
        record.substring(0, separator) == String(ssidLength) &&
        record.length() >= static_cast<size_t>(separator + 1 + ssidLength) &&
        record.length() <= static_cast<size_t>(separator + 1 + ssidLength + 64)) {
      lkgSsid_ = record.substring(separator + 1, separator + 1 + ssidLength);
      lkgPassword_ = record.substring(separator + 1 + ssidLength);
    } else if (record.isEmpty()) {
      lkgSsid_ = preferences_.getString("ssid", "");
      lkgPassword_ = preferences_.getString("password", "");
    } else {
      lastError_ = "LKG_RECORD_INVALID";
    }
    preferences_.end();
  }
  lkgAvailable_ = !lkgSsid_.isEmpty() && lkgSsid_.length() <= 32 && lkgPassword_.length() <= 64;
  restoreLkg();
}

void NetworkManager::beginAssociation() {
  if (!staConfigured_) return;
  WiFi.begin(staSsid_.c_str(), staPassword_.c_str());
  associationActive_ = true;
  lastConnectAttemptMs_ = millis();
  ++reconnectCount_;
  Serial.printf("[Network] Connecting STA to %s\n", staSsid_.c_str());
}

void NetworkManager::promoteCandidate() {
  const String record = String(staSsid_.length()) + ":" + staSsid_ + staPassword_;
  const bool opened = preferences_.begin("node-wifi", false);
  const bool saved = opened && preferences_.putString("lkg", record) == record.length();
  if (opened) preferences_.end();
  if (!saved) {
    failCandidate("LKG_SAVE_FAILED"); // One write attempt; preserve the previous LKG.
    return;
  }
  lkgSsid_ = staSsid_;
  lkgPassword_ = staPassword_;
  lkgAvailable_ = true;
  candidateActive_ = false;
  candidateConfirming_ = false;
  candidateStartedMs_ = candidateConnectedMs_ = 0;
  lastError_ = "NONE";
}

void NetworkManager::restoreLkg() {
  candidateActive_ = false;
  candidateConfirming_ = false;
  candidateStartedMs_ = candidateConnectedMs_ = 0;
  staSsid_ = lkgSsid_;
  staPassword_ = lkgPassword_;
  staConfigured_ = lkgAvailable_;
}

void NetworkManager::failCandidate(const char* reason) {
  lastError_ = reason;
  stopMdns();
  WiFi.disconnect(false, false);
  restoreLkg();
  associationActive_ = false;
  reconnectEnabled_ = lkgAvailable_;
  if (lkgAvailable_) beginAssociation();
}

void NetworkManager::stopMdns() {
  if (mdnsActive_) MDNS.end();
  mdnsActive_ = false;
  lastMdnsAttemptMs_ = 0;
}

void NetworkManager::updateMdns() {
  if (!staConnected()) {
    stopMdns();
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
