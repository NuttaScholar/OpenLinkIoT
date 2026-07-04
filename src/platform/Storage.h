#pragma once

#include <Arduino.h>

class Storage {
public:
  virtual ~Storage() {}
  virtual bool begin() = 0;
  virtual String getString(const char* ns, const char* key, const String& fallback = "") = 0;
  virtual bool putString(const char* ns, const char* key, const String& value) = 0;
  virtual bool clearNamespace(const char* ns) = 0;
};
