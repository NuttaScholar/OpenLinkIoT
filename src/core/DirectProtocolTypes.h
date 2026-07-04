#pragma once

#include <Arduino.h>

struct WifiItem {
  String SSID;
  int32_t strength;
  bool security;
};
