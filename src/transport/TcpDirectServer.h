#pragma once

#include "../core/DeviceCommandRouter.h"
#include "../platform/PlatformCompat.h"

class TcpDirectServer {
public:
  void setDebug(bool enabled) {
    debugEnabled = enabled;
  }

  void begin(uint16_t port, DeviceCommandRouter& commandRouter) {
    router = &commandRouter;
    server = WiFiServer(port);
    server.begin();
    listenPort = port;
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: TCP server started port=");
      Serial.println(listenPort);
    }
  }

  void loop() {
    if (router == nullptr) {
      return;
    }

    if (!client || !client.connected()) {
      client = server.available();
      if (debugEnabled && client && client.connected()) {
        Serial.print("OpenLinkIoT debug: TCP client connected ");
        Serial.print(client.remoteIP());
        Serial.print(":");
        Serial.println(client.remotePort());
      }
      return;
    }

    if (!client.available()) {
      return;
    }

    int lenValue = client.read();
    if (lenValue < 0) {
      return;
    }

    uint8_t passwordLength = (uint8_t)lenValue;
    String password = readPassword(passwordLength);
    String command = client.readStringUntil('\n');
    command.trim();

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: TCP receive command=");
      Serial.print(command);
      Serial.print(" passwordBytes=");
      Serial.println(passwordLength);
    }

    String response = router->handleTextCommand(command, password);
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: TCP send bytes=");
      Serial.println(response.length());
    }
    client.println(response);
    client.flush();
  }

private:
  WiFiServer server = WiFiServer(0);
  WiFiClient client;
  DeviceCommandRouter* router = nullptr;
  uint16_t listenPort = 0;
  bool debugEnabled = false;

  String readPassword(uint8_t passwordLength) {
    String password;
    password.reserve(passwordLength);

    uint32_t startedAt = millis();
    while (password.length() < passwordLength && millis() - startedAt < 1000) {
      while (client.available() && password.length() < passwordLength) {
        password += (char)client.read();
      }
      delay(1);
    }

    return password;
  }
};
