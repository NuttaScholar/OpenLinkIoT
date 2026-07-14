#include <OpenLinkIoT.h>

OpenLinkIoT device;

const char* modes[] = {"Auto", "Eco", "Boost"};

void printState() {
  bool power = false;
  int mode = 0;
  String message;

  Serial.println("Current state:");

  if (device.getState("power", power)) {
    Serial.print("  power: ");
    Serial.println(power ? "on" : "off");
  }

  if (device.getState("mode", mode)) {
    Serial.print("  mode: ");
    if (mode >= 0 && mode < 3) {
      Serial.println(modes[mode]);
    } else {
      Serial.println(mode);
    }
  }

  if (device.getState("message", message)) {
    Serial.print("  message: ");
    Serial.println(message);
  }
}

void printHelp() {
  Serial.println("Commands:");
  Serial.println("  status          Read all component state with getState");
  Serial.println("  on              Set power on with setState");
  Serial.println("  off             Set power off with setState");
  Serial.println("  toggle          Read power, invert it, then setState");
  Serial.println("  mode 0|1|2      Set button group state");
  Serial.println("  message <text>  Set text field state");
  Serial.println("  publish         Publish all state to MQTT Shadow Data");
  Serial.println("  reset           Clear WiFi and device config");
}

void handleSerialCommand() {
  if (!Serial.available()) {
    return;
  }

  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command.length() == 0) {
    return;
  }

  if (command.equalsIgnoreCase("help")) {
    printHelp();
    return;
  }

  if (command.equalsIgnoreCase("status")) {
    printState();
    return;
  }

  if (command.equalsIgnoreCase("on")) {
    device.setState("power", true, true);
    printState();
    return;
  }

  if (command.equalsIgnoreCase("off")) {
    device.setState("power", false, true);
    printState();
    return;
  }

  if (command.equalsIgnoreCase("toggle")) {
    bool power = false;
    if (device.getState("power", power)) {
      device.setState("power", !power, true);
    }
    printState();
    return;
  }

  if (command.startsWith("mode ")) {
    int mode = command.substring(5).toInt();
    if (mode >= 0 && mode < 3) {
      device.setState("mode", mode, true);
    } else {
      Serial.println("Mode must be 0, 1, or 2.");
    }
    printState();
    return;
  }

  if (command.startsWith("message ")) {
    String message = command.substring(8);
    message.trim();
    device.setState("message", message, true);
    printState();
    return;
  }

  if (command.equalsIgnoreCase("publish")) {
    device.publishState();
    Serial.println("Published current state.");
    return;
  }

  if (command.equalsIgnoreCase("reset")) {
    Serial.println("Serial reset command received: clearing WiFi and device config");
    device.resetConfig();
    Serial.println("Reset complete. Restart the board to use the default setup mode.");
    return;
  }

  Serial.println("Unknown command. Type help for commands.");
}

void setup() {
  Serial.begin(115200);
  Serial.println("Type help in Serial Monitor to see setState/getState commands.");

  DeviceConfig config("Set Get State", OpenLinkDeviceType::home);
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.addSwitchComponent(
    SwitchComponent("power", "Power", false)
  );
  device.addButtonGroupComponent(
    ButtonGroupComponent("mode", "Mode", modes, 3, 0, 96)
  );
  device.addTextFieldComponent(
    TextFieldComponent("message", "Message", "", OPENLINK_TEXT_INPUT_TEXT, "Hello", false)
  );

  device.begin(config);
  printHelp();
  printState();
}

void loop() {
  device.loop();
  handleSerialCommand();
}
