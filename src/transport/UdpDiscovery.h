#pragma once

#include "../core/DeviceConfig.h"
#include "../core/DeviceIdentity.h"
#include "../platform/Crc32.h"
#include "../platform/PlatformCompat.h"
#include "../platform/Storage.h"

class UdpDiscovery {
public:
  void setDebug(bool enabled) {
    debugEnabled = enabled;
  }

  void begin(const DeviceConfig& deviceConfig, Storage& deviceStorage) {
    config = &deviceConfig;
    storage = &deviceStorage;
    udp.begin(OPENLINK_IOT_DISCOVERY_RX_PORT);
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: UDP discovery listening port=");
      Serial.println(OPENLINK_IOT_DISCOVERY_RX_PORT);
    }
  }

  void loop() {
    int packetSize = udp.parsePacket();
    if (packetSize <= 0) {
      return;
    }

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: UDP receive ");
      Serial.print(udp.remoteIP());
      Serial.print(":");
      Serial.print(udp.remotePort());
      Serial.print(" bytes=");
      Serial.println(packetSize);
    }

    uint8_t buffer[80];
    int len = udp.read(buffer, sizeof(buffer) - 1);
    if (len <= 0) {
      log("UDP read failed");
      return;
    }

    buffer[len] = '\0';
    if (len >= HEADER_SIZE && memcmp(buffer, "NTSCL", MAGIC_SIZE) == 0 && shouldRespondToRequest(buffer, len)) {
      sendResponse(udp.remoteIP(), udp.remotePort(), buffer, HEADER_SIZE);
    } else {
      log("UDP discovery request ignored");
    }
  }

  void sendResponse(IPAddress targetIp, uint16_t targetPort, const uint8_t* requestHeader) {
    sendResponse(targetIp, targetPort, requestHeader, HEADER_SIZE);
  }

private:
  enum {
    MAGIC_SIZE = 5,
    HEADER_SIZE = 11,
  };

  WiFiUDP udp;
  const DeviceConfig* config = nullptr;
  Storage* storage = nullptr;
  bool debugEnabled = false;

  bool hasDevicePassword() {
    return storage != nullptr && storage->getString("device", "password", "").length() > 0;
  }

  bool shouldRespondToRequest(uint8_t* packet, int packetSize) {
    if (packetSize <= HEADER_SIZE) {
      return true;
    }

    String requestedMac = "";
    for (int i = HEADER_SIZE; i < packetSize; i++) {
      if (packet[i] == '\0') {
        break;
      }
      requestedMac += (char)packet[i];
    }

    requestedMac.trim();
    if (requestedMac.length() == 0) {
      return true;
    }

    return DeviceIdentity::normalizeMac(requestedMac) == DeviceIdentity::normalizedMac();
  }

  void sendResponse(IPAddress targetIp, uint16_t targetPort, const uint8_t* header, uint8_t headerSize) {
    String data = String(config->name) + ";" +
                  DeviceIdentity::macAddress() + ";" +
                  String(hasDevicePassword() ? "1" : "0") + ";" +
                  DeviceIdentity::currentIp() + ";" +
                  String(OPENLINK_IOT_TCP_PORT);

    uint8_t dataLength = data.length();
    int totalLen = 2 + dataLength;
    uint8_t* raw = (uint8_t*)malloc(totalLen);
    if (raw == nullptr) {
      return;
    }

    int idx = 0;
    raw[idx++] = totalLen;
    raw[idx++] = static_cast<uint8_t>(config->type);
    memcpy(raw + idx, data.c_str(), dataLength);

    uint32_t crc = calculateCrc32(raw, totalLen);

    udp.beginPacket(targetIp, targetPort);
    udp.write(header, headerSize);
    udp.write(raw, totalLen);
    udp.write((uint8_t)((crc >> 24) & 0xFF));
    udp.write((uint8_t)((crc >> 16) & 0xFF));
    udp.write((uint8_t)((crc >> 8) & 0xFF));
    udp.write((uint8_t)(crc & 0xFF));
    udp.endPacket();

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: UDP send discovery response ");
      Serial.print(targetIp);
      Serial.print(":");
      Serial.print(targetPort);
      Serial.print(" bytes=");
      Serial.println(headerSize + totalLen + 4);
    }

    free(raw);
  }

  void log(const char* message) {
    if (!debugEnabled) {
      return;
    }

    Serial.print("OpenLinkIoT debug: ");
    Serial.println(message);
  }
};
