#include <OpenLinkIoT.h>

OpenLinkIoT device;
bool switchOneState = false;
bool switchTwoState = false;
bool switchThreeState = false;

void onSwitchChanged(const char* componentId, bool value) {
  Serial.print(componentId);
  Serial.println(value ? " on" : " off");
}

void handleSerialResetCommand() {
  if (!Serial.available()) {
    return;
  }

  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command.equalsIgnoreCase("reset")) {
    Serial.println("Serial reset command received: clearing WiFi and device config");
    device.resetConfig();
    Serial.println("Reset complete. Restart the board to use the default setup mode.");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Type reset in Serial Monitor to clear WiFi and device config.");

  DeviceConfig config("Basice Device", OpenLinkDeviceType::unknow);
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.addSwitchComponent(
    SwitchComponent("switch1", "Switch 1", switchOneState, onSwitchChanged)
  );
  device.addSwitchComponent(
    SwitchComponent("switch2", "Switch 2", switchTwoState, onSwitchChanged)
  );
  device.addSwitchComponent(
    SwitchComponent("switch3", "Switch 3", switchThreeState, onSwitchChanged)
  );

  device.begin(config);
}

void loop() {
  device.loop();
  handleSerialResetCommand();
}
