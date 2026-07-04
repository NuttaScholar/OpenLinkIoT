#pragma once

#include "../platform/PlatformCompat.h"
#include "../platform/WifiCompat.h"

class DeviceIdentity {
public:
  static String macAddress() {
    return WifiCompat::staMacAddress();
  }

  static String normalizedMac() {
    return normalizeMac(macAddress());
  }

  static String currentIp() {
    return WifiCompat::currentIp();
  }

  static String normalizeMac(String mac) {
    mac.toUpperCase();
    mac.replace(":", "");
    mac.replace("-", "");
    mac.replace(" ", "");
    return mac;
  }
};
