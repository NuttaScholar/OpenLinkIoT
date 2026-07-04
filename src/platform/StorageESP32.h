#pragma once

#include "PlatformCompat.h"
#include "Storage.h"

#if defined(ESP32)
#include <Preferences.h>

class StorageESP32 : public Storage {
public:
  bool begin() override {
    return true;
  }

  String getString(const char* ns, const char* key, const String& fallback = "") override {
    Preferences prefs;
    if (!prefs.begin(ns, true)) {
      return fallback;
    }

    String value = prefs.getString(key, fallback);
    prefs.end();
    return value;
  }

  bool putString(const char* ns, const char* key, const String& value) override {
    Preferences prefs;
    if (!prefs.begin(ns, false)) {
      return false;
    }

    size_t written = prefs.putString(key, value);
    prefs.end();
    return written == value.length();
  }

  bool clearNamespace(const char* ns) override {
    Preferences prefs;
    if (!prefs.begin(ns, false)) {
      return false;
    }

    bool ok = prefs.clear();
    prefs.end();
    return ok;
  }
};
#endif
