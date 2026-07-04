#pragma once

#include "PlatformCompat.h"

class WifiCompat {
public:
  static bool isApMode() {
#if defined(ESP32)
    wifi_mode_t mode = WiFi.getMode();
    return mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA;
#else
    WiFiMode_t mode = WiFi.getMode();
    return mode == WIFI_AP || mode == WIFI_AP_STA;
#endif
  }

  static bool isOpenNetwork(int index) {
#if defined(ESP32)
    return WiFi.encryptionType(index) == WIFI_AUTH_OPEN;
#else
    return WiFi.encryptionType(index) == ENC_TYPE_NONE;
#endif
  }

  static bool getStaMac(uint8_t mac[6]) {
#if defined(ESP32)
    return esp_read_mac(mac, ESP_MAC_WIFI_STA) == ESP_OK;
#else
    return wifi_get_macaddr(STATION_IF, mac);
#endif
  }

  static String staMacAddress() {
    uint8_t mac[6];
    if (!getStaMac(mac)) {
      return WiFi.macAddress();
    }

    char buffer[18];
    snprintf(
      buffer,
      sizeof(buffer),
      "%02X:%02X:%02X:%02X:%02X:%02X",
      mac[0],
      mac[1],
      mac[2],
      mac[3],
      mac[4],
      mac[5]
    );

    return String(buffer);
  }

  static bool copyStaMacToSoftAp() {
    uint8_t staMac[6];

    if (!getStaMac(staMac)) {
      return false;
    }

#if defined(ESP32)
    return esp_wifi_set_mac(WIFI_IF_AP, staMac) == ESP_OK;
#else
    return wifi_set_macaddr(SOFTAP_IF, staMac);
#endif
  }

  static String currentIp() {
    if (isApMode()) {
      return WiFi.softAPIP().toString();
    }

    return WiFi.localIP().toString();
  }
};
