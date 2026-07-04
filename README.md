# OpenLinkIoT Arduino Library

OpenLinkIoT lets ESP32 and ESP8266 boards work with the OpenLinkIoT Mobile App through UDP discovery, direct TCP commands, NETPIE MQTT commands, and shared device state.

The library supports components under the UI IDs already supported by the app:

- `OPENLINK_UI_BUTTON_GROUP`
- `OPENLINK_UI_SET_DELAY_TIME`
- `OPENLINK_UI_SWITCH`
- `OPENLINK_UI_TEXT_FIELD`

Sketches configure device identity, WiFi setup AP name, TCP port, MQTT credentials, and components. Add components before `device.begin(config)`. Components are displayed in the same order they are added. If no component is added, the library uses the default set: `power`, `mode`, `delay`, and `targetTemp`.

Component constructors require `id`, `name`, and `callback`. Optional arguments after those required values set the component's initial state and display options.

```cpp
#include <OpenLinkIoT.h>

OpenLinkIoT device;

void onPowerCommand(const char* componentId, bool value) {
  Serial.println(value ? "Power on" : "Power off");
}

void onDelayCommand(const char* componentId, const OpenLinkDelayTimerValue& value) {
  if (value.action == OPENLINK_ACTION_RUN) {
    Serial.println("Delay timer completed");
  }

  Serial.print("Delay minutes: ");
  Serial.println(value.val.time.minutes);
}

void onModeCommand(const char* componentId, int value) {
  Serial.print("Mode index: ");
  Serial.println(value);
}

void onTargetTempCommand(const char* componentId, const String& value) {
  Serial.print("Target temp: ");
  Serial.println(value);
}

void setup() {
  Serial.begin(115200);

  DeviceConfig config("ESP Device", OpenLinkDeviceType::plug);
  config.mqtt.clientId = "netpie-client-id";
  config.mqtt.token = "netpie-token";
  config.mqtt.secret = "";
  config.powerButton = true;

  SwitchComponent power("power", "Power", onPowerCommand, false);
  device.addSwitchComponent(power);

  const char* modes[] = {"Auto", "Eco", "Boost"};
  ButtonGroupComponent mode("mode", "Mode", onModeCommand, modes, 3);
  device.addButtonGroupComponent(mode);

  DelayTimerComponent delay("delay", "Delay Timer", onDelayCommand, "Power");
  device.addDelayTimerComponent(delay);

  TextFieldComponent targetTemp("targetTemp", "Target Temp", onTargetTempCommand, "C", OPENLINK_TEXT_INPUT_NUMBER, "25");
  device.addTextFieldComponent(targetTemp);

  device.begin(config);
  device.sendNotify(OPENLINK_NOTIFY_INFO, "Device started");

  bool currentPower = false;
  if (device.getSwitchState("power", currentPower)) {
    Serial.println(currentPower ? "Power state is on" : "Power state is off");
  }

  device.setTextFieldState("targetTemp", "26");
}

void loop() {
  device.loop();
}
```

Discovery ports are fixed by the protocol:

- RX: `2300`
- TX: `2301`

## Device Type

`DeviceConfig.type` uses `OpenLinkDeviceType`. Values match the Mobile App `deviceType_e` order:

| Type | Value |
| --- | --- |
| `OpenLinkDeviceType::plug` | `0` |
| `OpenLinkDeviceType::light` | `1` |
| `OpenLinkDeviceType::fan` | `2` |
| `OpenLinkDeviceType::farm` | `3` |
| `OpenLinkDeviceType::home` | `4` |
| `OpenLinkDeviceType::sequrity` | `5` |
| `OpenLinkDeviceType::unknow` | `6` |

## Dependencies

- ArduinoJson
- ArduinoMqttClient
- ESP32 or ESP8266 Arduino core

## Power Button

Set `config.powerButton = true` to show the device-level power button in the Mobile App. The app currently sends that button's command to component id `power`, so the library only enables `powerButton` when a `SwitchComponent` with id `power` is registered. If the matching switch is missing or has a different UI type, the device reports `powerButton = 0` and prints a Serial warning.

## Component State

Each component object keeps an initial state before it is registered. Use `value()` and `setValue(...)` before `device.add...Component(...)` to read or adjust that initial value.

After `device.begin(config)`, use the device state API to read or update live state:

```cpp
bool power = false;
device.getSwitchState("power", power);
device.setSwitchState("power", true);

int mode = 0;
device.getButtonGroupState("mode", mode);
device.setButtonGroupState("mode", 1);

String targetTemp;
device.getTextFieldState("targetTemp", targetTemp);
device.setTextFieldState("targetTemp", "26");

String rawJson;
device.getComponentStateJson("targetTemp", rawJson);
device.setComponentStateJson("targetTemp", "\"27\"");
```

State setters update the local shared state only by default. MQTT shadow is used as a command response: when the device receives an MQTT command, the router applies the command and publishes the resulting state payload to shadow.

## Delay Timer

`DelayTimerComponent` keeps its own non-blocking countdown inside `device.loop()`. When the app sends `OPENLINK_ACTION_RUN` with a non-zero time, the callback is delayed until the countdown reaches `0:0:0`; the callback then receives the target `value.val.action`. Commands with no time or `0` time still call back immediately.

The component state is updated with the current remaining time while it runs, so `GST` and direct control responses can show the latest countdown value. MQTT shadow is not updated on every countdown tick; it is published only as a response to an MQTT command. `OPENLINK_ACTION_PAUSE` stores the remaining time, another `OPENLINK_ACTION_RUN` resumes it, and `OPENLINK_ACTION_STOP` clears the active timer.

## Notify

Call `sendNotify(type, message)` to update the notify value in the shared state buffer. The next MQTT command response includes the notify field in NETPIE Shadow Data:

```json
{
  "data": {
    "notify": {
      "type": 0,
      "message": "Device started"
    }
  }
}
```

Notify type values match the Mobile App message severity enum:

| Constant | Value | Meaning |
| --- | --- | --- |
| `OPENLINK_NOTIFY_INFO` | `0` | Info |
| `OPENLINK_NOTIFY_WARNING` | `1` | Warning |
| `OPENLINK_NOTIFY_ERROR` | `2` | Error |

Example:

```cpp
device.sendNotify(OPENLINK_NOTIFY_WARNING, "Low signal");
```
