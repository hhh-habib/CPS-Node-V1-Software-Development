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
  const String& staSsid() const;
  String staIp() const;
  String apIp() const;
  int rssi() const;
  int channel() const;
  int linkQualityPercent() const;
  const char* linkQualityLabel() const;
  uint8_t apClients() const;
  bool mdnsActive() const;
  String mdnsUrl() const;

 private:
  Preferences preferences_;
  String staSsid_;
  String staPassword_;
  bool staConfigured_ = false;
  bool associationActive_ = false;
  bool mdnsActive_ = false;
  bool scanActive_ = false;
  bool reconnectEnabled_ = true;
  uint32_t lastConnectAttemptMs_ = 0;
  uint32_t lastMdnsAttemptMs_ = 0;

  void loadCredentials();
  void beginAssociation();
  void updateMdns();
  static String jsonEscape(const String& value);
};
