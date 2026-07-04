#pragma once

#include "../core/DeviceConfig.h"
#include "../platform/PlatformCompat.h"
#include "../platform/WifiCompat.h"
#include "../platform/Storage.h"

enum WifiModeType {
  OPENLINK_IOT_WIFI_AP,
  OPENLINK_IOT_WIFI_STA
};

class WifiProvisioning {
public:
  WifiModeType begin(const DeviceConfig& deviceConfig, Storage& deviceStorage) {
    config = &deviceConfig;
    storage = &deviceStorage;

    if (hasCredentials()) {
      String ssid = storage->getString("wifi", "ssid", "");
      String password = storage->getString("wifi", "pass", "");
      if (connectSta(ssid.c_str(), password.c_str(), 15000)) {
        return OPENLINK_IOT_WIFI_STA;
      }
    }

    startAp(config->apSsid);
    return OPENLINK_IOT_WIFI_AP;
  }

  bool connectSta(const char* ssid, const char* password, uint32_t timeoutMs) {
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);

    uint32_t startedAt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startedAt < timeoutMs) {
      delay(500);
    }

    return WiFi.status() == WL_CONNECTED;
  }

  bool useSavedCredentials(const String& ssid, const String& password, uint32_t timeoutMs = 15000) {
    bool connected = connectSta(ssid.c_str(), password.c_str(), timeoutMs);
    if (connected) {
      Serial.println("OpenLinkIoT WiFi connected in STA mode. AP mode stopped.");
    } else if (config != nullptr) {
      Serial.println("OpenLinkIoT warning: WiFi connection failed. Returning to AP setup mode.");
      startAp(config->apSsid);
    }

    return connected;
  }

  void startAp(const char* apSsid) {
    WiFi.mode(WIFI_AP);
    if (!WifiCompat::copyStaMacToSoftAp()) {
      Serial.println("OpenLinkIoT warning: failed to set AP MAC address from STA MAC address.");
    }
    WiFi.softAP(apSsid);
  }

  bool saveCredentials(const String& ssid, const String& password) {
    if (storage == nullptr) {
      return false;
    }

    bool ok = storage->putString("wifi", "ssid", ssid);
    ok = storage->putString("wifi", "pass", password) && ok;
    return ok;
  }

  bool hasCredentials() {
    return storage != nullptr && storage->getString("wifi", "ssid", "").length() > 0;
  }

private:
  const DeviceConfig* config = nullptr;
  Storage* storage = nullptr;
};
