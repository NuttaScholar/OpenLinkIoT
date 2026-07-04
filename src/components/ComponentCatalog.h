#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

enum OpenLinkUiId {
  OPENLINK_UI_BUTTON_GROUP = 0,
  OPENLINK_UI_SET_DELAY_TIME = 1,
  OPENLINK_UI_SWITCH = 2,
  OPENLINK_UI_TEXT_FIELD = 3,
};

enum OpenLinkTextFieldInputMode : uint8_t {
  OPENLINK_TEXT_INPUT_TEXT = 0,
  OPENLINK_TEXT_INPUT_NUMBER = 1,
};

static constexpr uint8_t OPENLINK_MAX_COMPONENTS = 12;

enum OpenLinkValueType {
  OPENLINK_VALUE_BOOL,
  OPENLINK_VALUE_INT,
  OPENLINK_VALUE_STRING,
  OPENLINK_VALUE_DELAY_TIMER,
};

struct OpenLinkTimeValue {
  int hours = 0;
  int minutes = 0;
  int seconds = 0;
};

struct OpenLinkDelayTimerVal {
  bool action = false;
  bool hasTime = false;
  OpenLinkTimeValue time;
};

enum OpenLinkAction {
  OPENLINK_ACTION_RUN = 0,
  OPENLINK_ACTION_PAUSE = 1,
  OPENLINK_ACTION_STOP = 2,
  OPENLINK_ACTION_SETUP = 3,
};

struct OpenLinkDelayTimerValue {
  OpenLinkAction action = OPENLINK_ACTION_RUN;
  OpenLinkDelayTimerVal val;
};

struct OpenLinkComponentValue {
  OpenLinkValueType type = OPENLINK_VALUE_BOOL;
  bool boolValue = false;
  int intValue = 0;
  String stringValue;
  OpenLinkDelayTimerValue delayValue;

  bool asBool() const {
    return boolValue;
  }

  int asInt() const {
    return intValue;
  }

  const String& asString() const {
    return stringValue;
  }

  const OpenLinkDelayTimerValue& asDelay() const {
    return delayValue;
  }
};

typedef void (*SwitchComponentCallback)(const char* componentId, bool value);
typedef void (*ButtonGroupComponentCallback)(const char* componentId, int value);
typedef void (*DelayTimerComponentCallback)(const char* componentId, const OpenLinkDelayTimerValue& value);
typedef void (*TextFieldComponentCallback)(const char* componentId, const String& value);
typedef void (*CustomComponentCallback)(const char* componentId, const OpenLinkComponentValue& value);
typedef CustomComponentCallback ComponentChangeCallback;

class SwitchComponent {
public:
  const char* id = nullptr;
  const char* name = nullptr;
  SwitchComponentCallback callback = nullptr;
  bool state = false;

  SwitchComponent(
    const char* id,
    const char* name,
    SwitchComponentCallback callback,
    bool defaultValue = false
  )
    : id(id),
      name(name),
      callback(callback),
      state(defaultValue) {}

  bool value() const {
    return state;
  }

  void setValue(bool value) {
    state = value;
  }
};

class ButtonGroupComponent {
public:
  const char* id = nullptr;
  const char* name = nullptr;
  ButtonGroupComponentCallback callback = nullptr;
  const char* const* buttonLabels = nullptr;
  uint8_t labelCount = 0;
  int buttonSize = 96;
  int state = 0;

  ButtonGroupComponent(
    const char* id,
    const char* name,
    ButtonGroupComponentCallback callback,
    const char* const* buttonLabels,
    uint8_t labelCount,
    int defaultValue = 0,
    int buttonSize = 96
  )
    : id(id),
      name(name),
      callback(callback),
      buttonLabels(buttonLabels),
      labelCount(labelCount),
      buttonSize(buttonSize),
      state(defaultValue) {}

  int value() const {
    return state;
  }

  void setValue(int value) {
    state = value;
  }
};

class DelayTimerComponent {
public:
  const char* id = nullptr;
  const char* name = nullptr;
  DelayTimerComponentCallback callback = nullptr;
  const char* actionName = "Power";
  OpenLinkDelayTimerValue state;

  DelayTimerComponent(
    const char* id,
    const char* name,
    DelayTimerComponentCallback callback,
    const char* actionName = "Power"
  )
    : id(id),
      name(name),
      callback(callback),
      actionName(actionName) {
    state.action = OPENLINK_ACTION_SETUP;
    state.val.action = false;
    state.val.hasTime = true;
    state.val.time.hours = 0;
    state.val.time.minutes = 0;
    state.val.time.seconds = 0;
  }

  const OpenLinkDelayTimerValue& value() const {
    return state;
  }

  void setValue(const OpenLinkDelayTimerValue& value) {
    state = value;
  }
};

class TextFieldComponent {
public:
  const char* id = nullptr;
  const char* name = nullptr;
  TextFieldComponentCallback callback = nullptr;
  const char* unit = "";
  bool readonly = false;
  OpenLinkTextFieldInputMode inputMode = OPENLINK_TEXT_INPUT_TEXT;
  String state;

  TextFieldComponent(
    const char* id,
    const char* name,
    TextFieldComponentCallback callback,
    const char* unit = "",
    OpenLinkTextFieldInputMode inputMode = OPENLINK_TEXT_INPUT_TEXT,
    const char* defaultValue = "",
    bool readonly = false
  )
    : id(id),
      name(name),
      callback(callback),
      unit(unit),
      readonly(readonly),
      inputMode(inputMode),
      state(defaultValue != nullptr ? defaultValue : "") {}

  const String& value() const {
    return state;
  }

  void setValue(const String& value) {
    state = value;
  }
};

class CustomComponent {
public:
  const char* id = nullptr;
  const char* name = nullptr;
  CustomComponentCallback callback = nullptr;
  uint8_t uiid = OPENLINK_UI_SWITCH;
  const char* optionsJson = "{}";
  String stateJson;

  CustomComponent(
    const char* id,
    const char* name,
    CustomComponentCallback callback,
    uint8_t uiid = OPENLINK_UI_SWITCH,
    const char* optionsJson = "{}",
    const char* defaultValueJson = nullptr
  )
    : id(id),
      name(name),
      callback(callback),
      uiid(uiid),
      optionsJson(optionsJson),
      stateJson(defaultValueJson != nullptr ? defaultValueJson : "") {}

  const String& valueJson() const {
    return stateJson;
  }

  void setValueJson(const String& valueJson) {
    stateJson = valueJson;
  }
};

struct ComponentDefinition {
  String id;
  String name;
  uint8_t uiid = OPENLINK_UI_SWITCH;
  int sort = 0;
  String optionsJson = "{}";
  String defaultValueJson = "false";
  SwitchComponentCallback switchCallback = nullptr;
  ButtonGroupComponentCallback buttonGroupCallback = nullptr;
  DelayTimerComponentCallback delayTimerCallback = nullptr;
  TextFieldComponentCallback textFieldCallback = nullptr;
  CustomComponentCallback customCallback = nullptr;
};

class ComponentCatalog {
public:
  bool addSwitch(const SwitchComponent& component) {
    ComponentCallbacks callbacks;
    callbacks.switchCallback = component.callback;
    return addComponentInternal(component.id, component.name, callbacks, OPENLINK_UI_SWITCH, "{}", component.value() ? "true" : "false");
  }

  bool addButtonGroup(const ButtonGroupComponent& component) {
    if (component.labelCount > 0 && component.buttonLabels == nullptr) {
      return false;
    }

    DynamicJsonDocument optionsDoc(512);
    JsonArray labels = optionsDoc.createNestedArray("buttonLabels");
    for (uint8_t i = 0; i < component.labelCount; i++) {
      labels.add(component.buttonLabels[i]);
    }
    optionsDoc["buttonSize"] = component.buttonSize;

    String optionsJson;
    serializeJson(optionsDoc, optionsJson);
    ComponentCallbacks callbacks;
    callbacks.buttonGroupCallback = component.callback;
    return addComponentInternal(component.id, component.name, callbacks, OPENLINK_UI_BUTTON_GROUP, optionsJson.c_str(), String(component.value()).c_str());
  }

  bool addDelayTimer(const DelayTimerComponent& component) {
    DynamicJsonDocument optionsDoc(128);
    optionsDoc["actionName"] = component.actionName != nullptr ? component.actionName : "";

    String optionsJson;
    serializeJson(optionsDoc, optionsJson);
    ComponentCallbacks callbacks;
    callbacks.delayTimerCallback = component.callback;
    return addComponentInternal(component.id, component.name, callbacks, OPENLINK_UI_SET_DELAY_TIME, optionsJson.c_str(), delayValueJson(component.value()).c_str());
  }

  bool addTextField(const TextFieldComponent& component) {
    if (!isSupportedTextInputMode(component.inputMode)) {
      return false;
    }

    DynamicJsonDocument optionsDoc(192);
    optionsDoc["unit"] = component.unit != nullptr ? component.unit : "";
    optionsDoc["readonly"] = component.readonly;
    optionsDoc["inputMode"] = static_cast<uint8_t>(component.inputMode);

    String optionsJson;
    serializeJson(optionsDoc, optionsJson);

    DynamicJsonDocument valueDoc(96);
    valueDoc.set(component.value());
    String valueJson;
    serializeJson(valueDoc, valueJson);

    ComponentCallbacks callbacks;
    callbacks.textFieldCallback = component.callback;
    return addComponentInternal(component.id, component.name, callbacks, OPENLINK_UI_TEXT_FIELD, optionsJson.c_str(), valueJson.c_str());
  }

  bool addComponent(const CustomComponent& component) {
    ComponentCallbacks callbacks;
    callbacks.customCallback = component.callback;
    return addComponentInternal(
      component.id,
      component.name,
      callbacks,
      component.uiid,
      component.optionsJson,
      component.valueJson().length() > 0 ? component.valueJson().c_str() : nullptr
    );
  }

  const ComponentDefinition* find(const char* id) const {
    if (id == nullptr) {
      return nullptr;
    }

    for (uint8_t i = 0; i < count; i++) {
      if (components[i].id == id) {
        return &components[i];
      }
    }

    return nullptr;
  }

  uint8_t size() const {
    return count;
  }

  const ComponentDefinition& at(uint8_t index) const {
    return components[index];
  }

  void writeJson(JsonArray props) const {
    bool written[OPENLINK_MAX_COMPONENTS] = {false};

    for (uint8_t writtenCount = 0; writtenCount < count; writtenCount++) {
      int selectedIndex = -1;
      for (uint8_t i = 0; i < count; i++) {
        if (written[i]) {
          continue;
        }

        if (selectedIndex < 0 ||
            components[i].sort < components[selectedIndex].sort ||
            (components[i].sort == components[selectedIndex].sort && i < selectedIndex)) {
          selectedIndex = i;
        }
      }

      if (selectedIndex >= 0) {
        written[selectedIndex] = true;
        writeComponentJson(props, components[selectedIndex]);
      }
    }
  }

  static bool isSupportedUiId(uint8_t uiid) {
    return uiid == OPENLINK_UI_BUTTON_GROUP ||
           uiid == OPENLINK_UI_SET_DELAY_TIME ||
           uiid == OPENLINK_UI_SWITCH ||
           uiid == OPENLINK_UI_TEXT_FIELD;
  }

  static bool isSupportedTextInputMode(OpenLinkTextFieldInputMode inputMode) {
    return inputMode == OPENLINK_TEXT_INPUT_TEXT ||
           inputMode == OPENLINK_TEXT_INPUT_NUMBER;
  }

  static const char* defaultDelayValueJson() {
    return "{\"action\":3,\"val\":{\"action\":false,\"time\":{\"hours\":0,\"minutes\":0,\"seconds\":0}}}";
  }

  static String delayValueJson(const OpenLinkDelayTimerValue& value) {
    DynamicJsonDocument doc(256);
    JsonObject root = doc.to<JsonObject>();
    root["action"] = (int)value.action;
    JsonObject val = root.createNestedObject("val");
    val["action"] = value.val.action;
    if (value.val.hasTime) {
      JsonObject time = val.createNestedObject("time");
      time["hours"] = value.val.time.hours;
      time["minutes"] = value.val.time.minutes;
      time["seconds"] = value.val.time.seconds;
    } else {
      JsonObject time = val.createNestedObject("time");
      time["hours"] = 0;
      time["minutes"] = 0;
      time["seconds"] = 0;
    }

    String json;
    serializeJson(doc, json);
    return json;
  }

private:
  struct ComponentCallbacks {
    SwitchComponentCallback switchCallback = nullptr;
    ButtonGroupComponentCallback buttonGroupCallback = nullptr;
    DelayTimerComponentCallback delayTimerCallback = nullptr;
    TextFieldComponentCallback textFieldCallback = nullptr;
    CustomComponentCallback customCallback = nullptr;
  };

  ComponentDefinition components[OPENLINK_MAX_COMPONENTS];
  uint8_t count = 0;

  bool addComponentInternal(
    const char* id,
    const char* name,
    const ComponentCallbacks& callbacks,
    uint8_t uiid,
    const char* optionsJson = "{}",
    const char* defaultValueJson = nullptr
  ) {
    if (!isValidId(id) || !hasName(name) || !isSupportedUiId(uiid) || !hasRequiredCallback(callbacks, uiid) || count >= OPENLINK_MAX_COMPONENTS || find(id) != nullptr) {
      return false;
    }

    if (optionsJson == nullptr || !isValidJson(optionsJson)) {
      return false;
    }

    const char* valueJson = defaultValueJson != nullptr ? defaultValueJson : defaultValueForUiId(uiid);
    if (!isValidDefaultValue(uiid, valueJson)) {
      return false;
    }

    ComponentDefinition& item = components[count++];
    item.id = id;
    item.name = name != nullptr && strlen(name) > 0 ? name : id;
    item.uiid = uiid;
    item.sort = count - 1;
    item.optionsJson = optionsJson;
    item.defaultValueJson = valueJson;
    item.switchCallback = callbacks.switchCallback;
    item.buttonGroupCallback = callbacks.buttonGroupCallback;
    item.delayTimerCallback = callbacks.delayTimerCallback;
    item.textFieldCallback = callbacks.textFieldCallback;
    item.customCallback = callbacks.customCallback;
    return true;
  }

  bool isValidId(const char* id) const {
    if (id == nullptr || strlen(id) == 0) {
      return false;
    }

    for (const char* p = id; *p != '\0'; p++) {
      bool ok = (*p >= 'A' && *p <= 'Z') ||
                (*p >= 'a' && *p <= 'z') ||
                (*p >= '0' && *p <= '9') ||
                *p == '_' ||
                *p == '-';
      if (!ok) {
        return false;
      }
    }

    return true;
  }

  bool hasName(const char* name) const {
    return name != nullptr && strlen(name) > 0;
  }

  bool hasRequiredCallback(const ComponentCallbacks& callbacks, uint8_t uiid) const {
    if (uiid == OPENLINK_UI_SWITCH) {
      return callbacks.switchCallback != nullptr || callbacks.customCallback != nullptr;
    }
    if (uiid == OPENLINK_UI_BUTTON_GROUP) {
      return callbacks.buttonGroupCallback != nullptr || callbacks.customCallback != nullptr;
    }
    if (uiid == OPENLINK_UI_SET_DELAY_TIME) {
      return callbacks.delayTimerCallback != nullptr || callbacks.customCallback != nullptr;
    }
    if (uiid == OPENLINK_UI_TEXT_FIELD) {
      return callbacks.textFieldCallback != nullptr || callbacks.customCallback != nullptr;
    }
    return false;
  }

  bool isValidJson(const char* json) const {
    DynamicJsonDocument doc(768);
    return !deserializeJson(doc, json);
  }

  bool isValidDefaultValue(uint8_t uiid, const char* valueJson) const {
    DynamicJsonDocument doc(768);
    if (deserializeJson(doc, valueJson)) {
      return false;
    }

    JsonVariant value = doc.as<JsonVariant>();
    if (uiid == OPENLINK_UI_SWITCH) {
      return value.is<bool>();
    }

    if (uiid == OPENLINK_UI_BUTTON_GROUP) {
      return value.is<int>();
    }

    if (uiid == OPENLINK_UI_SET_DELAY_TIME) {
      return isValidDelayValue(value);
    }

    if (uiid == OPENLINK_UI_TEXT_FIELD) {
      return value.is<const char*>();
    }

    return false;
  }

  bool isValidDelayValue(JsonVariant value) const {
    if (!value.is<JsonObject>()) {
      return false;
    }

    JsonVariant commandAction = value["action"];
    JsonVariant sourceVal = value["val"];
    if (!commandAction.is<int>() || !sourceVal.is<JsonObject>()) {
      return false;
    }

    JsonVariant targetAction = sourceVal["action"];
    if (!targetAction.is<bool>()) {
      return false;
    }

    JsonVariant sourceTime = sourceVal["time"];
    return sourceTime.isNull() ||
           (sourceTime.is<JsonObject>() &&
            sourceTime["hours"].is<int>() &&
            sourceTime["minutes"].is<int>() &&
            sourceTime["seconds"].is<int>());
  }

  const char* defaultValueForUiId(uint8_t uiid) const {
    if (uiid == OPENLINK_UI_SWITCH) {
      return "false";
    }
    if (uiid == OPENLINK_UI_BUTTON_GROUP) {
      return "0";
    }
    if (uiid == OPENLINK_UI_SET_DELAY_TIME) {
      return defaultDelayValueJson();
    }
    return "\"\"";
  }

  void writeComponentJson(JsonArray props, const ComponentDefinition& component) const {
    JsonObject obj = props.createNestedObject();
    obj["id"] = component.id;
    obj["name"] = component.name;
    obj["uiid"] = component.uiid;
    obj["sort"] = component.sort;

    DynamicJsonDocument optionsDoc(768);
    if (!deserializeJson(optionsDoc, component.optionsJson) && optionsDoc.is<JsonObject>()) {
      obj["options"] = optionsDoc.as<JsonObject>();
    }
  }
};
