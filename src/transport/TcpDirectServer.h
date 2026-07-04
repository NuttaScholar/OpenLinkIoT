#pragma once

#include "../core/DeviceCommandRouter.h"
#include "../platform/PlatformCompat.h"

class TcpDirectServer {
public:
  void begin(uint16_t port, DeviceCommandRouter& commandRouter) {
    router = &commandRouter;
    server = WiFiServer(port);
    server.begin();
  }

  void loop() {
    if (router == nullptr) {
      return;
    }

    if (!client || !client.connected()) {
      client = server.available();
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

    String response = router->handleTextCommand(command, password);
    client.println(response);
    client.flush();
  }

private:
  WiFiServer server = WiFiServer(0);
  WiFiClient client;
  DeviceCommandRouter* router = nullptr;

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
