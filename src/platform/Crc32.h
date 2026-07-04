#pragma once

#include <Arduino.h>

#if defined(ESP32)
#include <esp_crc.h>
#endif

inline uint32_t calculateCrc32(const uint8_t* data, size_t length) {
#if defined(ESP32)
  return esp_crc32_le(0, data, length);
#else
  uint32_t crc = ~0UL;
  for (size_t i = 0; i < length; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++) {
      if (crc & 1) {
        crc = (crc >> 1) ^ 0xEDB88320UL;
      } else {
        crc >>= 1;
      }
    }
  }
  return ~crc;
#endif
}
