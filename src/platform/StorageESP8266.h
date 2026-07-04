#pragma once

#include "PlatformCompat.h"
#include "Storage.h"

#if defined(ESP8266)
#include <EEPROM.h>

class StorageESP8266 : public Storage {
public:
  bool begin() override {
    EEPROM.begin(EEPROM_SIZE);
    return true;
  }

  String getString(const char* ns, const char* key, const String& fallback = "") override {
    Slot slot;
    if (!findSlot(ns, key, slot)) {
      return fallback;
    }

    String value;
    for (uint16_t i = 0; i < slot.length; i++) {
      char c = (char)EEPROM.read(slot.offset + i);
      if (c == '\0' || c == (char)0xFF) {
        break;
      }
      value += c;
    }

    return value.length() > 0 ? value : fallback;
  }

  bool putString(const char* ns, const char* key, const String& value) override {
    Slot slot;
    if (!findSlot(ns, key, slot)) {
      return false;
    }

    uint16_t maxLength = slot.length - 1;
    for (uint16_t i = 0; i < slot.length; i++) {
      char c = (i < value.length() && i < maxLength) ? value[i] : '\0';
      EEPROM.write(slot.offset + i, (uint8_t)c);
    }

    return EEPROM.commit();
  }

  bool clearNamespace(const char* ns) override {
    bool touched = false;
    Slot slots[] = {
      {"wifi", "ssid", 0, 64},
      {"wifi", "pass", 64, 96},
      {"device", "password", 160, 96},
    };

    for (uint8_t i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) {
      if (String(slots[i].ns) != ns) {
        continue;
      }

      touched = true;
      for (uint16_t j = 0; j < slots[i].length; j++) {
        EEPROM.write(slots[i].offset + j, 0);
      }
    }

    return touched ? EEPROM.commit() : false;
  }

private:
  struct Slot {
    const char* ns;
    const char* key;
    uint16_t offset;
    uint16_t length;
  };

  static constexpr uint16_t EEPROM_SIZE = 256;

  bool findSlot(const char* ns, const char* key, Slot& out) {
    Slot slots[] = {
      {"wifi", "ssid", 0, 64},
      {"wifi", "pass", 64, 96},
      {"device", "password", 160, 96},
    };

    for (uint8_t i = 0; i < sizeof(slots) / sizeof(slots[0]); i++) {
      if (String(slots[i].ns) == ns && String(slots[i].key) == key) {
        out = slots[i];
        return true;
      }
    }

    return false;
  }
};
#endif
