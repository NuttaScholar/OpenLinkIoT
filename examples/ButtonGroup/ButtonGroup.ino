#include <OpenLinkIoT.h>

OpenLinkIoT device;

const char* modes[] = {"Auto", "Eco", "Boost"};
int currentMode = 0;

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

void onModeChanged(const char* componentId, int value) {
  if (value < 0 || value >= 3) {
    return;
  }

  currentMode = value;
  Serial.print("Mode: ");
  Serial.println(modes[currentMode]);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Type reset in Serial Monitor to clear WiFi and device config.");

  DeviceConfig config("Button Group", OpenLinkDeviceType::fan);
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  ButtonGroupComponent mode(
    "mode",
    "Mode",
    modes,
    3,
    currentMode,
    96,
    onModeChanged
  );
  device.addButtonGroupComponent(mode);

  device.begin(config);
}

void loop() {
  device.loop();
  handleSerialResetCommand();
}
