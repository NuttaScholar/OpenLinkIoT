#pragma once

#include <Arduino.h>

#if defined(ESP32)
  #include <WiFi.h>
  #include <WiFiUdp.h>
  #if __has_include(<esp_mac.h>)
    #include <esp_mac.h>
  #else
    #include <esp_system.h>
  #endif
  #include <esp_wifi.h>
  #define OPENLINK_IOT_PLATFORM_ESP32 1
#elif defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiUdp.h>
  extern "C" {
    #include <user_interface.h>
  }
  #define OPENLINK_IOT_PLATFORM_ESP8266 1
#else
  #error "OpenLinkIoT supports ESP32 and ESP8266 only."
#endif
