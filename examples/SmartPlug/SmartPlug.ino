#include <OpenLinkIoT.h>

static constexpr uint8_t RELAY_PIN = 26;
static constexpr bool RELAY_ACTIVE_HIGH = true;
static constexpr uint8_t BUTTON_PIN = 0;
static constexpr bool BUTTON_ACTIVE_LOW = true;
static constexpr unsigned long BUTTON_DEBOUNCE_MS = 50;
static constexpr unsigned long RESET_HOLD_MS = 5000;

OpenLinkIoT device;
bool powerState = false;
bool lastButtonReading = false;
bool buttonPressed = false;
bool longPressHandled = false;
unsigned long buttonChangedAt = 0;
unsigned long buttonPressedAt = 0;

void setRelay(bool value) {
  powerState = value;
  digitalWrite(RELAY_PIN, value == RELAY_ACTIVE_HIGH ? HIGH : LOW);
  Serial.println(value ? "Relay on" : "Relay off");
}

bool isZeroTime(const OpenLinkTimeValue& time) {
  return time.hours == 0 && time.minutes == 0 && time.seconds == 0;
}

bool readButtonPressed() {
  int level = digitalRead(BUTTON_PIN);
  return BUTTON_ACTIVE_LOW ? level == LOW : level == HIGH;
}

void togglePowerFromButton() {
  bool nextPowerState = !powerState;
  Serial.print("Button power: ");
  setRelay(nextPowerState);
  device.setSwitchState("power", nextPowerState);
}

void resetDeviceConfigFromButton() {
  Serial.println("Reset button held: clearing WiFi and device config");
  device.resetConfig();
  delay(200);
#if defined(ESP32) || defined(ESP8266)
  ESP.restart();
#endif
}

void handlePhysicalButton() {
  bool reading = readButtonPressed();
  unsigned long now = millis();

  if (reading != lastButtonReading) {
    lastButtonReading = reading;
    buttonChangedAt = now;
  }

  if (now - buttonChangedAt < BUTTON_DEBOUNCE_MS) {
    return;
  }

  if (reading == buttonPressed) {
    if (buttonPressed &&
        !longPressHandled &&
        now - buttonPressedAt >= RESET_HOLD_MS) {
      longPressHandled = true;
      resetDeviceConfigFromButton();
    }
    return;
  }

  buttonPressed = reading;
  if (buttonPressed) {
    buttonPressedAt = now;
    longPressHandled = false;
    return;
  }

  if (!longPressHandled) {
    togglePowerFromButton();
  }
}

const char* actionName(OpenLinkAction action) {
  switch (action) {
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

void onPowerChanged(const char* componentId, bool value) {
  Serial.print(componentId);
  Serial.print(": ");
  setRelay(value);
}

void onDelayChanged(const char* componentId, const OpenLinkDelayTimerValue& value) {
  Serial.print("Delay action: ");
  Serial.println(actionName(value.action));

  if (value.val.hasTime) {
    Serial.print("Timer target: ");
    Serial.println(value.val.action ? "on" : "off");
    Serial.print("Timer duration: ");
    Serial.print(value.val.time.hours);
    Serial.print(":");
    Serial.print(value.val.time.minutes);
    Serial.print(":");
    Serial.println(value.val.time.seconds);
  }

  if (value.action == OPENLINK_ACTION_RUN) {
    if (!value.val.hasTime || isZeroTime(value.val.time)) {
      setRelay(value.val.action);
      device.setSwitchState("power", value.val.action, false);
      device.setNotify(
        OPENLINK_NOTIFY_INFO,
        value.val.action ? "Timer turned plug on" : "Timer turned plug off"
      );
    } else {
      Serial.println("Delay timer running");
    }
  }

  if (value.action == OPENLINK_ACTION_PAUSE) {
    Serial.println("Delay timer paused");
  }

  if (value.action == OPENLINK_ACTION_STOP) {
    Serial.println("Delay timer stopped");
  }
}

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, BUTTON_ACTIVE_LOW ? INPUT_PULLUP : INPUT);
  lastButtonReading = readButtonPressed();
  buttonPressed = lastButtonReading;
  setRelay(powerState);

  DeviceConfig config("Smart Plug", OpenLinkDeviceType::plug);
  config.powerButton = true;
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.addSwitchComponent(
    SwitchComponent("power", "Power", onPowerChanged, powerState)
  );
  device.addDelayTimerComponent(
    DelayTimerComponent("delay", "Delay Timer", onDelayChanged, "Power")
  );

  device.begin(config);
  device.sendNotify(OPENLINK_NOTIFY_INFO, "Smart plug ready");
}

void loop() {
  device.loop();
  handlePhysicalButton();
}
