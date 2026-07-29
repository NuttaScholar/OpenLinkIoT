#include <OpenLinkIoT.h>

OpenLinkIoT device;
bool relayState = false;

void handleSerialResetCommand()
{
  if (!Serial.available())
  {
    return;
  }

  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command.equalsIgnoreCase("reset"))
  {
    Serial.println("Serial reset command received: clearing WiFi and device config");
    device.resetConfig();
    Serial.println("Reset complete. Restart the board to use the default setup mode.");
  }
}

const char *actionName(OpenLinkAction action)
{
  switch (action)
  {
  case OPENLINK_ACTION_RUN:
    return "run";
  case OPENLINK_ACTION_PAUSE:
    return "pause";
  case OPENLINK_ACTION_STOP:
    return "stop";
  case OPENLINK_ACTION_SETUP:
    return "setup";
  default:
    return "unknown";
  }
}

void onRelayChanged(const char *componentId, bool value)
{
  relayState = value;
  Serial.println(value ? "Relay on" : "Relay off");
}

void onDelayChanged(const char *componentId, const OpenLinkDelayTimerValue &value)
{
  Serial.print("Delay action: ");
  Serial.println(actionName(value.action));

  if (value.action == OPENLINK_ACTION_SETUP)
  {
    Serial.print("Target relay state: ");
    Serial.println(value.val.action ? "on" : "off");

    if (!value.val.isZeroTime)
    {
      Serial.print("Time: ");
      Serial.print(value.val.time.hours);
      Serial.print(":");
      Serial.print(value.val.time.minutes);
      Serial.print(":");
      Serial.println(value.val.time.seconds);
    }
  }

  if (value.action == OPENLINK_ACTION_RUN)
  {
    if (value.val.isZeroTime)
    {
      relayState = value.val.action;
      Serial.println(relayState ? "Relay timer completed on" : "Relay timer completed off");
    }
    else
    {
      Serial.println("Delay timer running");
    }
  }
}

void setup()
{
  Serial.begin(115200);
  Serial.println("Type reset in Serial Monitor to clear WiFi and device config.");

  DeviceConfig config("Delay Timer", OpenLinkDeviceType::plug);
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.addSwitchComponent(
      SwitchComponent("relay", "Relay", relayState, onRelayChanged));
  device.addDelayTimerComponent(
      DelayTimerComponent("delay", "Delay Timer", "Relay", onDelayChanged));

  device.begin(config);
}

void loop()
{
  device.loop();
  handleSerialResetCommand();
}
