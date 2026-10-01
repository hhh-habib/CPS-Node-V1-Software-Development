#pragma once

#include <Arduino.h>
#include <Preferences.h>
#include <WiFi.h>

class NetworkManager {
 public:
  void begin();
  void update();
  bool connectSta(const String& ssid, const String& password);
  void disconnectSta(bool forgetCredentials);
  String scanJson();

  bool staConfigured() const;
  bool staConnected() const;
  String staStatusName() const;
  String staSsid() const;
  String staIp() const;
  String apIp() const;
  int rssi() const;
  int channel() const;
  int linkQualityPercent() const;
  const char* linkQualityLabel() const;
  uint8_t apClients() const;
  bool mdnsActive() const;
  String mdnsUrl() const;
  bool apActive() const;
  bool candidateActive() const;
  bool lastKnownGoodAvailable() const;
  bool reconnectEnabled() const;
  uint32_t reconnectCount() const;
  const char* lastError() const;

 private:
  Preferences preferences_;
  String staSsid_;
  String staPassword_;
  String lkgSsid_;
  String lkgPassword_;
  bool lkgAvailable_ = false;
  bool candidateActive_ = false;
  bool candidateConfirming_ = false;
  bool staEverConnected_ = false;
  bool apStarted_ = false;
  bool staConfigured_ = false;
  bool associationActive_ = false;
  bool mdnsActive_ = false;
  bool scanActive_ = false;
  bool reconnectEnabled_ = true;
  uint32_t lastConnectAttemptMs_ = 0;
  uint32_t lastMdnsAttemptMs_ = 0;
  uint32_t candidateStartedMs_ = 0;
  uint32_t candidateConnectedMs_ = 0;
  uint32_t reconnectCount_ = 0;
  const char* lastError_ = "NONE";

  void loadCredentials();
  void beginAssociation();
  void promoteCandidate();
  void failCandidate(const char* reason);
  void restoreLkg();
  void stopMdns();
  void updateMdns();
  static String jsonEscape(const String& value);
};
