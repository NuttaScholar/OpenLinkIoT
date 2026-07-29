# OpenLinkIoT Arduino Library

OpenLinkIoT lets ESP32 and ESP8266 boards work with the OpenLinkIoT Mobile App through WiFi setup, UDP discovery, direct TCP commands, NETPIE MQTT commands, and shared device state.

The library is designed for sketches that define a device profile and a list of app components, then call `device.loop()` continuously.

## Features

- ESP32 and ESP8266 support
- WiFi provisioning through setup AP mode
- UDP discovery for the mobile app
- Direct TCP command server
- NETPIE MQTT command and Shadow Data update support
- Switch, button group, delay timer, text field, and custom component registration
- Device-level power button support through a `power` switch component
- Generic runtime component state getters and setters
- Notify message state for app feedback
- Saved WiFi/device config reset helper

## Dependencies

- ArduinoJson
- ArduinoMqttClient
- ESP32 or ESP8266 Arduino core

The library metadata is in `library.properties`; architectures are `esp32,esp8266`.

## Quick Start

```cpp
#include <OpenLinkIoT.h>

OpenLinkIoT device;
bool powerState = false;

void onPowerChanged(const char* componentId, bool value) {
  powerState = value;
  Serial.println(value ? "Power on" : "Power off");
}

void setup() {
  Serial.begin(115200);

  DeviceConfig config("Smart Plug", OpenLinkDeviceType::plug);
  config.powerButton = true;
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";
  config.mqtt.secret = "";

  device.addSwitchComponent(
    SwitchComponent("power", "Power", powerState, onPowerChanged)
  );

  device.begin(config);
  device.sendNotify(OPENLINK_NOTIFY_INFO, "Device started");
}

void loop() {
  device.loop();
}
```

Add all components before `device.begin(config)`. Components are displayed in the same order they are added. A device can register up to `OPENLINK_MAX_COMPONENTS` components, currently `12`.

## Configuration

`DeviceConfig` defines the app-visible device profile, setup AP name, power button behavior, and MQTT connection.

```cpp
DeviceConfig config("Device Name", OpenLinkDeviceType::plug, "OPENLINK_SETUP");
config.powerButton = true;
config.mqtt.host = "mqtt.netpie.io";
config.mqtt.port = 1883;
config.mqtt.clientId = "your_netpie_client_id";
config.mqtt.token = "your_netpie_token";
config.mqtt.secret = "";
```

Defaults:

| Field | Default |
| --- | --- |
| `name` | `ESP Device` |
| `type` | `OpenLinkDeviceType::unknow` |
| `apSsid` | `OPENLINK_SETUP` |
| `powerButton` | `false` |
| `mqtt.host` | `mqtt.netpie.io` |
| `mqtt.port` | `1883` |

`config.mqtt.clientId` and `config.mqtt.token` are required for MQTT. If they are empty, local discovery and direct TCP control can still work, but MQTT will not connect.

String values are referenced by pointer in `DeviceConfig` and `MqttConfig`, so keep those strings alive for the lifetime of the config/device.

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

Alias constants are also available: `OPENLINK_DEVICE_PLUG`, `OPENLINK_DEVICE_LIGHT`, `OPENLINK_DEVICE_FAN`, `OPENLINK_DEVICE_FARM`, `OPENLINK_DEVICE_HOME`, `OPENLINK_DEVICE_SEQURITY`, and `OPENLINK_DEVICE_UNKNOW`.

## WiFi Setup And Reset

On boot, the library tries saved WiFi credentials first. If no credentials are saved or connection fails, it starts setup AP mode using `config.apSsid`.

The app can save WiFi credentials through the direct command protocol. To clear saved WiFi credentials and the device password, call:

```cpp
device.resetConfig();
```

Restart the board after reset to return to the default setup flow.

## Components

Supported app UI IDs:

| UI ID | Constant | Component class | Value type |
| --- | --- | --- | --- |
| `0` | `OPENLINK_UI_BUTTON_GROUP` | `ButtonGroupComponent` | `int` |
| `1` | `OPENLINK_UI_SET_DELAY_TIME` | `DelayTimerComponent` | `OpenLinkDelayTimerValue` |
| `2` | `OPENLINK_UI_SWITCH` | `SwitchComponent` | `bool` |
| `3` | `OPENLINK_UI_TEXT_FIELD` | `TextFieldComponent` | `String` |

Component IDs must be non-empty and may contain letters, numbers, `_`, and `-`. Component names must be non-empty. IDs must be unique.

Each built-in component constructor requires `id` and `name`. Callback arguments are optional; pass `nullptr` or omit them when the sketch only needs shared app state. Other optional arguments set the initial state and display options.

### Switch

```cpp
void onSwitchChanged(const char* componentId, bool value) {}

SwitchComponent power("power", "Power", false, onSwitchChanged);
device.addSwitchComponent(power);
```

### Button Group

```cpp
void onModeChanged(const char* componentId, int value) {}

const char* modes[] = {"Auto", "Eco", "Boost"};
ButtonGroupComponent mode("mode", "Mode", modes, 3, 0, 96, onModeChanged);
device.addButtonGroupComponent(mode);
```

Constructor arguments are `id`, `name`, `buttonLabels`, `labelCount`, `defaultValue`, `buttonSize`, and optional `callback`.

### Delay Timer

```cpp
void onDelayChanged(const char* componentId, const OpenLinkDelayTimerValue& value) {}

DelayTimerComponent delay("delay", "Delay Timer", "Power", onDelayChanged);
device.addDelayTimerComponent(delay);
```

`OpenLinkAction` values:

| Constant | Value |
| --- | --- |
| `OPENLINK_ACTION_RUN` | `0` |
| `OPENLINK_ACTION_PAUSE` | `1` |
| `OPENLINK_ACTION_STOP` | `2` |
| `OPENLINK_ACTION_SETUP` | `3` |

`DelayTimerComponent` uses a non-blocking countdown inside `device.loop()`. When the app sends `OPENLINK_ACTION_RUN` with a non-zero time, the callback runs immediately with the configured time and runs again with zero time when the countdown completes. The completion callback receives the target `value.val.action`. Commands with no time or zero time call back immediately.

`value.val.isZeroTime` is derived from `value.val.time` and is `true` only when
`hours`, `minutes`, and `seconds` are all zero.

`OPENLINK_ACTION_PAUSE` stores the remaining time, another `OPENLINK_ACTION_RUN` resumes it, and `OPENLINK_ACTION_STOP` clears the active timer.

### Text Field

```cpp
void onTextChanged(const char* componentId, const String& value) {}

TextFieldComponent targetTemp(
  "targetTemp",
  "Target Temp",
  "C",
  OPENLINK_TEXT_INPUT_NUMBER,
  "25",
  false,
  onTextChanged
);
device.addTextFieldComponent(targetTemp);
```

Text input modes:

| Constant | Value |
| --- | --- |
| `OPENLINK_TEXT_INPUT_TEXT` | `0` |
| `OPENLINK_TEXT_INPUT_NUMBER` | `1` |

Constructor arguments are `id`, `name`, `unit`, `inputMode`, `defaultValue`, `readonly`, and optional `callback`.

### Custom Component

Use `CustomComponent` when you need to register a supported UI ID with manually supplied options and default value JSON.

```cpp
void onCustomChanged(const char* componentId, const OpenLinkComponentValue& value) {}

CustomComponent custom(
  "customSwitch",
  "Custom Switch",
  OPENLINK_UI_SWITCH,
  "{}",
  "false",
  onCustomChanged
);
device.addCustomComponent(custom);
```

`optionsJson` and `defaultValueJson` must be valid JSON and must match the selected UI type.

## Power Button

Set `config.powerButton = true` to show the device-level power button in the Mobile App.

The app sends the device-level power command to component id `power`, so the library only enables `powerButton` when a `SwitchComponent` with id `power` is registered. If the matching switch is missing or has a different UI type, the device reports `powerButton = 0` and prints a Serial warning.

## Component State

Before registration, each component object keeps its initial state. Use `value()` and `setValue(...)` before `device.add...Component(...)` to read or change it.

After `device.begin(config)`, use the generic device state API to read or update live state:

```cpp
bool power = false;
device.getState("power", power);
device.setState("power", true);

int mode = 0;
device.getState("mode", mode);
device.setState("mode", 1);

OpenLinkDelayTimerValue delayValue;
device.getState("delay", delayValue);
device.setState("delay", delayValue);

String targetTemp;
device.getState("targetTemp", targetTemp);
device.setState("targetTemp", "26");

OpenLinkComponentValue value;
if (device.getState("power", value) && value.type == OPENLINK_VALUE_BOOL) {
  bool currentPower = value.asBool();
}

String rawJson;
device.getComponentStateJson("targetTemp", rawJson);
device.setComponentStateJson("targetTemp", "\"27\"");
```

State setters update local shared state by default. Pass `true` as the final argument to publish the changed state to MQTT Shadow Data immediately:

```cpp
device.setState("power", true, true);
device.publishState("power");
device.publishState();
```

`publishState(componentId)` publishes one component. `publishState()` publishes all component state plus notify state. Publishing only works when MQTT is configured and connected.

## Notify

Call `sendNotify(type, message)` or `setNotify(type, message)` to update the notify value in the shared state buffer.

```cpp
device.sendNotify(OPENLINK_NOTIFY_WARNING, "Low signal");
```

Notify type values:

| Constant | Value | Meaning |
| --- | --- | --- |
| `OPENLINK_NOTIFY_INFO` | `0` | Info |
| `OPENLINK_NOTIFY_WARNING` | `1` | Warning |
| `OPENLINK_NOTIFY_ERROR` | `2` | Error |

Notify appears in Shadow Data as:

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

## Protocol Constants

Discovery ports are fixed by the protocol:

| Direction | Constant | Port |
| --- | --- | --- |
| RX | `OPENLINK_IOT_DISCOVERY_RX_PORT` | `2300` |
| TX | `OPENLINK_IOT_DISCOVERY_TX_PORT` | `2301` |

Direct TCP control uses:

| Constant | Port |
| --- | --- |
| `OPENLINK_IOT_TCP_PORT` | `5000` |

MQTT topics:

| Constant | Topic |
| --- | --- |
| `OPENLINK_IOT_MQTT_COMMAND_TOPIC` | `@msg/cmd` |
| `OPENLINK_IOT_MQTT_SHADOW_UPDATE_TOPIC` | `@shadow/data/update` |

Maximum MQTT command payload size is `OPENLINK_IOT_MAX_PAYLOAD_BYTES`, currently `2048`.

## Direct Commands

The direct command router supports:

| Command | Meaning |
| --- | --- |
| `GWL` | Get scanned WiFi list |
| `GDP` | Get device profile and component metadata |
| `VI` | Verify identity/password |
| `GST` | Get all state |
| `GST:<componentId>` | Get one component state |
| `SPW:<password>` | Save device password |
| `SWF:<ssid>,<password>` | Save WiFi credentials and reconnect |
| `CTL:<json>` | Apply component control payload |

If a device password has been saved, commands must include the matching password. `CTL` with an invalid password returns the current shadow data instead of applying the command.

## Examples

Available sketches:

| Example | Purpose |
| --- | --- |
| `Basice` | Three switch components and Serial `reset` command |
| `ButtonGroup` | Button group component with mode selection |
| `DelayTime` | Relay switch plus delay timer |
| `PowerAndNotify` | Device-level power button, notify messages, and text fields |
| `SetAndGetState` | Serial commands that demonstrate `setState` and `getState` |
| `SmartPlug` | Relay, physical button, long-press config reset, power button, and delay timer |

Most examples accept `reset` in Serial Monitor to call `device.resetConfig()`. `SmartPlug` resets by holding the physical button for `RESET_HOLD_MS`.
