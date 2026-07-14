#include <OpenLinkIoT.h>

OpenLinkIoT device;
bool powerState = false;
String notifyMessage = "Power state changed";
String valueMessage = "0";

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

void onPowerChanged(const char* componentId, bool value) {
  powerState = value;
  Serial.print(componentId);
  Serial.println(value ? " on" : " off");

  device.sendNotify(
    value ? OPENLINK_NOTIFY_INFO : OPENLINK_NOTIFY_WARNING,
    notifyMessage.c_str()
  );
}

void onNotifyMessageChanged(const char* componentId, const String& value) {
  notifyMessage = value;
  notifyMessage.trim();

  if (notifyMessage.length() == 0) {
    notifyMessage = "Power state changed";
  }

  Serial.print(componentId);
  Serial.print(": ");
  Serial.println(notifyMessage);
  device.sendNotify(OPENLINK_NOTIFY_INFO, notifyMessage.c_str());
}

void onValueChanged(const char* componentId, const String& value) {
  valueMessage = value;
  valueMessage.trim();

  if (valueMessage.length() == 0) {
    valueMessage = "0";
  }

  Serial.print(componentId);
  Serial.print(": ");
  Serial.println(valueMessage);
}

void setup() {
  Serial.begin(115200);
  Serial.println("Type reset in Serial Monitor to clear WiFi and device config.");

  DeviceConfig config("Power Notify", OpenLinkDeviceType::plug);
  config.powerButton = true;
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.addSwitchComponent(
    SwitchComponent("power", "Power", powerState, onPowerChanged)
  );
  device.addTextFieldComponent(
    TextFieldComponent("notifyMsg", "Notify Message", "", OPENLINK_TEXT_INPUT_TEXT, notifyMessage.c_str(), false, onNotifyMessageChanged)
  );
  device.addTextFieldComponent(
    TextFieldComponent("value", "Number", "", OPENLINK_TEXT_INPUT_NUMBER, "0", false, onValueChanged)
  );

  device.begin(config);
  device.sendNotify(OPENLINK_NOTIFY_INFO, "Device started");
}

void loop() {
  device.loop();
  handleSerialResetCommand();
}
