#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "../components/ComponentCatalog.h"

class DeviceControlState {
public:
  static constexpr const char* COMPONENT_POWER = "power";
  static constexpr const char* COMPONENT_MODE = "mode";
  static constexpr const char* COMPONENT_DELAY = "delay";
  static constexpr const char* COMPONENT_TARGET_TEMP = "targetTemp";
  static constexpr const char* FIELD_NOTIFY = "notify";

  void begin(const ComponentCatalog& componentCatalog) {
    catalog = &componentCatalog;
    stateCount = 0;
    hasNotify = true;
    notifyType = 0;
    notifyMessage = "";

    for (uint8_t i = 0; i < catalog->size() && i < OPENLINK_MAX_COMPONENTS; i++) {
      const ComponentDefinition& component = catalog->at(i);
      states[stateCount].id = component.id;
      states[stateCount].valueJson = component.defaultValueJson;
      resetDelayTimer(stateCount);
      stateCount++;
    }
  }

  void onComponentChanged(ComponentChangeCallback callback) {
    changeCallback = callback;
  }

  bool applyComponentCommand(const char* componentId, JsonVariant value) {
    if (componentId == nullptr || strlen(componentId) == 0) {
      return false;
    }

    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    StateEntry* state = findState(componentId);
    if (component == nullptr || state == nullptr) {
      return false;
    }

    String valueJson;
    OpenLinkComponentValue typedValue;
    if (!normalizeValue(*component, value, valueJson, typedValue)) {
      return false;
    }

    uint8_t stateIndex = state - states;
    bool callCallback = true;
    if (component->uiid == OPENLINK_UI_SET_DELAY_TIME) {
      if (!applyDelayTimerCommand(stateIndex, *state, valueJson, typedValue.delayValue, callCallback)) {
        return false;
      }
    } else {
      state->valueJson = valueJson;
    }

    if (callCallback) {
      callComponentCallback(*component, componentId, typedValue);

      if (changeCallback != nullptr) {
        changeCallback(componentId, typedValue);
      }
    }

    return true;
  }

  bool updateDelayTimers(String& changedComponentId) {
    changedComponentId = "";

    for (uint8_t i = 0; i < stateCount; i++) {
      const ComponentDefinition* component = catalog != nullptr ? catalog->find(states[i].id.c_str()) : nullptr;
      if (component == nullptr || component->uiid != OPENLINK_UI_SET_DELAY_TIME) {
        continue;
      }

      if (updateDelayTimer(i, *component)) {
        changedComponentId = states[i].id;
        return true;
      }
    }

    return false;
  }

  bool getState(const char* componentId, OpenLinkComponentValue& value) const {
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (component == nullptr) {
      return false;
    }

    if (component->uiid == OPENLINK_UI_SWITCH) {
      bool boolValue = false;
      if (!getState(componentId, boolValue)) {
        return false;
      }
      value.type = OPENLINK_VALUE_BOOL;
      value.boolValue = boolValue;
      return true;
    }

    if (component->uiid == OPENLINK_UI_BUTTON_GROUP) {
      int intValue = 0;
      if (!getState(componentId, intValue)) {
        return false;
      }
      value.type = OPENLINK_VALUE_INT;
      value.intValue = intValue;
      return true;
    }

    if (component->uiid == OPENLINK_UI_SET_DELAY_TIME) {
      OpenLinkDelayTimerValue delayValue;
      if (!getState(componentId, delayValue)) {
        return false;
      }
      value.type = OPENLINK_VALUE_DELAY_TIMER;
      value.delayValue = delayValue;
      return true;
    }

    if (component->uiid == OPENLINK_UI_TEXT_FIELD) {
      String stringValue;
      if (!getState(componentId, stringValue)) {
        return false;
      }
      value.type = OPENLINK_VALUE_STRING;
      value.stringValue = stringValue;
      return true;
    }

    return false;
  }

  bool setState(const char* componentId, const OpenLinkComponentValue& value) {
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (component == nullptr) {
      return false;
    }

    if (component->uiid == OPENLINK_UI_SWITCH && value.type == OPENLINK_VALUE_BOOL) {
      return setState(componentId, value.boolValue);
    }

    if (component->uiid == OPENLINK_UI_BUTTON_GROUP && value.type == OPENLINK_VALUE_INT) {
      return setState(componentId, value.intValue);
    }

    if (component->uiid == OPENLINK_UI_SET_DELAY_TIME && value.type == OPENLINK_VALUE_DELAY_TIMER) {
      return setState(componentId, value.delayValue);
    }

    if (component->uiid == OPENLINK_UI_TEXT_FIELD && value.type == OPENLINK_VALUE_STRING) {
      return setState(componentId, value.stringValue);
    }

    return false;
  }

  bool getState(const char* componentId, bool& value) const {
    return readBoolState(componentId, value);
  }

  bool setState(const char* componentId, bool value) {
    return writeBoolState(componentId, value);
  }

  bool getState(const char* componentId, int& value) const {
    return readIntState(componentId, value);
  }

  bool setState(const char* componentId, int value) {
    return writeIntState(componentId, value);
  }

  bool getState(const char* componentId, OpenLinkDelayTimerValue& value) const {
    return readDelayTimerState(componentId, value);
  }

  bool setState(const char* componentId, const OpenLinkDelayTimerValue& value) {
    return writeDelayTimerState(componentId, value);
  }

  bool getState(const char* componentId, String& value) const {
    return readStringState(componentId, value);
  }

  bool setState(const char* componentId, const String& value) {
    return writeStringState(componentId, value);
  }

  bool setState(const char* componentId, const char* value) {
    return writeStringState(componentId, String(value != nullptr ? value : ""));
  }

  bool getComponentStateJson(const char* componentId, String& valueJson) const {
    const StateEntry* state = findState(componentId);
    if (state == nullptr) {
      return false;
    }

    valueJson = state->valueJson;
    return true;
  }

  bool setComponentStateJson(const char* componentId, const String& valueJson) {
    StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr) {
      return false;
    }

    DynamicJsonDocument doc(768);
    if (deserializeJson(doc, valueJson)) {
      return false;
    }

    String normalizedJson;
    OpenLinkComponentValue typedValue;
    if (!normalizeValue(*component, doc.as<JsonVariant>(), normalizedJson, typedValue)) {
      return false;
    }

    uint8_t stateIndex = state - states;
    if (component->uiid == OPENLINK_UI_SET_DELAY_TIME) {
      resetDelayTimer(stateIndex);
    }

    state->valueJson = normalizedJson;
    return true;
  }

  void setNotify(uint8_t type, const char* message) {
    notifyType = type;
    notifyMessage = message != nullptr ? message : "";
    hasNotify = true;
  }

  String buildShadowDataJson(const char* onlyComponentId = nullptr) {
    DynamicJsonDocument doc(2048);
    JsonObject data = doc.createNestedObject("data");

    writeShadowData(data, onlyComponentId);

    String jsonStr;
    serializeJson(doc, jsonStr);
    return jsonStr;
  }

  void writeShadowData(JsonObject data, const char* onlyComponentId = nullptr) {
    if (onlyComponentId != nullptr && strcmp(onlyComponentId, FIELD_NOTIFY) == 0) {
      if (hasNotify) {
        writeNotify(data);
      }

      return;
    }

    for (uint8_t i = 0; i < stateCount; i++) {
      if (onlyComponentId != nullptr && states[i].id != onlyComponentId) {
        continue;
      }

      writeStateValue(data, states[i]);
    }

    if (hasNotify && onlyComponentId == nullptr) {
      writeNotify(data);
    }
  }

private:
  struct StateEntry {
    String id;
    String valueJson;
  };

  struct DelayTimerRuntime {
    bool active = false;
    bool paused = false;
    bool targetAction = false;
    unsigned long startedAt = 0;
    unsigned long durationMs = 0;
    unsigned long remainingMs = 0;
    unsigned long lastRemainingSeconds = 0;
  };

  const ComponentCatalog* catalog = nullptr;
  StateEntry states[OPENLINK_MAX_COMPONENTS];
  DelayTimerRuntime delayTimers[OPENLINK_MAX_COMPONENTS];
  uint8_t stateCount = 0;
  ComponentChangeCallback changeCallback = nullptr;
  bool hasNotify = false;
  uint8_t notifyType = 0;
  String notifyMessage;

  bool readBoolState(const char* componentId, bool& value) const {
    const StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_SWITCH) {
      return false;
    }

    DynamicJsonDocument doc(32);
    if (deserializeJson(doc, state->valueJson) || !doc.as<JsonVariant>().is<bool>()) {
      return false;
    }

    value = doc.as<bool>();
    return true;
  }

  bool writeBoolState(const char* componentId, bool value) {
    StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_SWITCH) {
      return false;
    }

    state->valueJson = value ? "true" : "false";
    return true;
  }

  bool readIntState(const char* componentId, int& value) const {
    const StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_BUTTON_GROUP) {
      return false;
    }

    DynamicJsonDocument doc(32);
    if (deserializeJson(doc, state->valueJson) || !doc.as<JsonVariant>().is<int>()) {
      return false;
    }

    value = doc.as<int>();
    return true;
  }

  bool writeIntState(const char* componentId, int value) {
    StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_BUTTON_GROUP) {
      return false;
    }

    state->valueJson = String(value);
    return true;
  }

  bool readDelayTimerState(const char* componentId, OpenLinkDelayTimerValue& value) const {
    const StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_SET_DELAY_TIME) {
      return false;
    }

    DynamicJsonDocument doc(256);
    if (deserializeJson(doc, state->valueJson)) {
      return false;
    }

    String normalizedJson;
    OpenLinkDelayTimerValue normalizedValue;
    if (!buildDelayStateJson(doc.as<JsonVariant>(), normalizedJson, normalizedValue)) {
      return false;
    }

    value = normalizedValue;
    return true;
  }

  bool writeDelayTimerState(const char* componentId, const OpenLinkDelayTimerValue& value) {
    StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_SET_DELAY_TIME) {
      return false;
    }

    uint8_t stateIndex = state - states;
    resetDelayTimer(stateIndex);
    state->valueJson = ComponentCatalog::delayValueJson(value);
    return true;
  }

  bool readStringState(const char* componentId, String& value) const {
    const StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_TEXT_FIELD) {
      return false;
    }

    DynamicJsonDocument doc(128);
    if (deserializeJson(doc, state->valueJson) || !doc.as<JsonVariant>().is<const char*>()) {
      return false;
    }

    value = doc.as<const char*>();
    return true;
  }

  bool writeStringState(const char* componentId, const String& value) {
    StateEntry* state = findState(componentId);
    const ComponentDefinition* component = catalog != nullptr ? catalog->find(componentId) : nullptr;
    if (state == nullptr || component == nullptr || component->uiid != OPENLINK_UI_TEXT_FIELD) {
      return false;
    }

    DynamicJsonDocument doc(128);
    doc.set(value);
    String valueJson;
    serializeJson(doc, valueJson);
    state->valueJson = valueJson;
    return true;
  }

  void callComponentCallback(
    const ComponentDefinition& component,
    const char* componentId,
    const OpenLinkComponentValue& value
  ) {
    if (component.uiid == OPENLINK_UI_SWITCH && component.switchCallback != nullptr) {
      component.switchCallback(componentId, value.asBool());
      return;
    }

    if (component.uiid == OPENLINK_UI_BUTTON_GROUP && component.buttonGroupCallback != nullptr) {
      component.buttonGroupCallback(componentId, value.asInt());
      return;
    }

    if (component.uiid == OPENLINK_UI_SET_DELAY_TIME && component.delayTimerCallback != nullptr) {
      component.delayTimerCallback(componentId, value.asDelay());
      return;
    }

    if (component.uiid == OPENLINK_UI_TEXT_FIELD && component.textFieldCallback != nullptr) {
      component.textFieldCallback(componentId, value.asString());
      return;
    }

    if (component.customCallback != nullptr) {
      component.customCallback(componentId, value);
    }
  }

  StateEntry* findState(const char* componentId) {
    for (uint8_t i = 0; i < stateCount; i++) {
      if (states[i].id == componentId) {
        return &states[i];
      }
    }

    return nullptr;
  }

  const StateEntry* findState(const char* componentId) const {
    for (uint8_t i = 0; i < stateCount; i++) {
      if (states[i].id == componentId) {
        return &states[i];
      }
    }

    return nullptr;
  }

  bool normalizeValue(
    const ComponentDefinition& component,
    JsonVariant value,
    String& valueJson,
    OpenLinkComponentValue& typedValue
  ) {
    if (component.uiid == OPENLINK_UI_SWITCH) {
      if (!value.is<bool>()) {
        return false;
      }
      typedValue.type = OPENLINK_VALUE_BOOL;
      typedValue.boolValue = value.as<bool>();
      valueJson = value.as<bool>() ? "true" : "false";
      return true;
    }

    if (component.uiid == OPENLINK_UI_BUTTON_GROUP) {
      if (!value.is<int>()) {
        return false;
      }
      typedValue.type = OPENLINK_VALUE_INT;
      typedValue.intValue = value.as<int>();
      valueJson = String(value.as<int>());
      return true;
    }

    if (component.uiid == OPENLINK_UI_SET_DELAY_TIME) {
      typedValue.type = OPENLINK_VALUE_DELAY_TIMER;
      return buildDelayStateJson(value, valueJson, typedValue.delayValue);
    }

    if (component.uiid == OPENLINK_UI_TEXT_FIELD) {
      if (!value.is<const char*>()) {
        return false;
      }
      typedValue.type = OPENLINK_VALUE_STRING;
      typedValue.stringValue = value.as<const char*>();
      DynamicJsonDocument doc(96);
      doc.set(value.as<const char*>());
      serializeJson(doc, valueJson);
      return valueJson.length() > 0;
    }

    return false;
  }

  bool buildDelayStateJson(
    JsonVariant value,
    String& valueJson,
    OpenLinkDelayTimerValue& typedValue
  ) const {
    if (!value.is<JsonObject>()) {
      return false;
    }

    JsonVariant commandAction = value["action"];
    JsonVariant sourceVal = value["val"];
    if (!commandAction.is<int>() || !sourceVal.is<JsonObject>()) {
      return false;
    }

    int actionValue = commandAction.as<int>();
    if (actionValue < OPENLINK_ACTION_RUN || actionValue > OPENLINK_ACTION_SETUP) {
      return false;
    }

    JsonVariant targetAction = sourceVal["action"];
    if (!targetAction.is<bool>()) {
      return false;
    }

    DynamicJsonDocument normalizedDoc(512);
    JsonObject normalized = normalizedDoc.to<JsonObject>();
    normalized["action"] = actionValue;
    typedValue.action = (OpenLinkAction)actionValue;

    JsonObject normalizedVal = normalized.createNestedObject("val");
    normalizedVal["action"] = targetAction.as<bool>();
    typedValue.val.action = targetAction.as<bool>();

    JsonVariant sourceTime = sourceVal["time"];
    typedValue.val.hasTime = false;
    if (!sourceTime.isNull()) {
      if (!sourceTime.is<JsonObject>() ||
          !sourceTime["hours"].is<int>() ||
          !sourceTime["minutes"].is<int>() ||
          !sourceTime["seconds"].is<int>()) {
        return false;
      }

      int hours = sourceTime["hours"].as<int>();
      int minutes = sourceTime["minutes"].as<int>();
      int seconds = sourceTime["seconds"].as<int>();
      if (hours < 0 || minutes < 0 || seconds < 0) {
        return false;
      }

      JsonObject normalizedTime = normalizedVal.createNestedObject("time");
      normalizedTime["hours"] = hours;
      normalizedTime["minutes"] = minutes;
      normalizedTime["seconds"] = seconds;

      typedValue.val.hasTime = true;
      typedValue.val.time.hours = hours;
      typedValue.val.time.minutes = minutes;
      typedValue.val.time.seconds = seconds;
    }

    valueJson = "";
    serializeJson(normalizedDoc, valueJson);
    return valueJson.length() > 0;
  }

  bool applyDelayTimerCommand(
    uint8_t stateIndex,
    StateEntry& state,
    const String& valueJson,
    const OpenLinkDelayTimerValue& typedValue,
    bool& callCallback
  ) {
    DelayTimerRuntime& timer = delayTimers[stateIndex];
    callCallback = true;

    if (typedValue.action == OPENLINK_ACTION_SETUP) {
      resetDelayTimer(stateIndex);
      state.valueJson = valueJson;
      return true;
    }

    if (typedValue.action == OPENLINK_ACTION_STOP) {
      resetDelayTimer(stateIndex);
      state.valueJson = valueJson;
      return true;
    }

    if (typedValue.action == OPENLINK_ACTION_PAUSE) {
      if (timer.active && !timer.paused) {
        timer.remainingMs = remainingDelayMs(timer);
        timer.durationMs = timer.remainingMs;
        timer.lastRemainingSeconds = msToSeconds(timer.remainingMs);
        timer.paused = true;
        state.valueJson = buildDelayValueJson(typedValue.action, timer.targetAction, true, timer.remainingMs);
      } else {
        state.valueJson = valueJson;
      }
      return true;
    }

    if (typedValue.action != OPENLINK_ACTION_RUN) {
      state.valueJson = valueJson;
      return true;
    }

    if (timer.active && timer.paused) {
      timer.startedAt = millis();
      timer.durationMs = timer.remainingMs;
      timer.paused = false;
      timer.lastRemainingSeconds = msToSeconds(timer.remainingMs);
      state.valueJson = buildDelayValueJson(OPENLINK_ACTION_RUN, timer.targetAction, true, timer.remainingMs);
      return true;
    }

    unsigned long durationMs = typedValue.val.hasTime ? delayTimeToMs(typedValue.val.time) : 0;
    if (!typedValue.val.hasTime || durationMs == 0) {
      resetDelayTimer(stateIndex);
      state.valueJson = valueJson;
      return true;
    }

    Serial.print("Delay timer command received: ");
    Serial.print(states[stateIndex].id);
    Serial.print(" target=");
    Serial.print(typedValue.val.action ? "on" : "off");
    Serial.print(" duration=");
    Serial.print(typedValue.val.time.hours);
    Serial.print(":");
    Serial.print(typedValue.val.time.minutes);
    Serial.print(":");
    Serial.println(typedValue.val.time.seconds);

    timer.active = true;
    timer.paused = false;
    timer.targetAction = typedValue.val.action;
    timer.startedAt = millis();
    timer.durationMs = durationMs;
    timer.remainingMs = durationMs;
    timer.lastRemainingSeconds = msToSeconds(durationMs);
    state.valueJson = buildDelayValueJson(OPENLINK_ACTION_RUN, timer.targetAction, true, durationMs);
    callCallback = false;
    return true;
  }

  bool updateDelayTimer(uint8_t stateIndex, const ComponentDefinition& component) {
    DelayTimerRuntime& timer = delayTimers[stateIndex];
    if (!timer.active || timer.paused) {
      return false;
    }

    unsigned long remainingMs = remainingDelayMs(timer);
    unsigned long remainingSeconds = msToSeconds(remainingMs);
    if (remainingSeconds == timer.lastRemainingSeconds && remainingMs > 0) {
      return false;
    }

    timer.remainingMs = remainingMs;
    timer.lastRemainingSeconds = remainingSeconds;
    states[stateIndex].valueJson = buildDelayValueJson(
      OPENLINK_ACTION_RUN,
      timer.targetAction,
      true,
      remainingMs
    );

    if (remainingMs > 0) {
      return true;
    }

    OpenLinkComponentValue completedValue;
    completedValue.type = OPENLINK_VALUE_DELAY_TIMER;
    completedValue.delayValue.action = OPENLINK_ACTION_RUN;
    completedValue.delayValue.val.action = timer.targetAction;
    completedValue.delayValue.val.hasTime = true;
    completedValue.delayValue.val.time.hours = 0;
    completedValue.delayValue.val.time.minutes = 0;
    completedValue.delayValue.val.time.seconds = 0;

    resetDelayTimer(stateIndex);
    callComponentCallback(component, states[stateIndex].id.c_str(), completedValue);
    if (changeCallback != nullptr) {
      changeCallback(states[stateIndex].id.c_str(), completedValue);
    }

    return true;
  }

  void resetDelayTimer(uint8_t stateIndex) {
    if (stateIndex >= OPENLINK_MAX_COMPONENTS) {
      return;
    }

    delayTimers[stateIndex] = DelayTimerRuntime();
  }

  unsigned long delayTimeToMs(const OpenLinkTimeValue& time) const {
    unsigned long totalSeconds =
      (unsigned long)time.hours * 3600UL +
      (unsigned long)time.minutes * 60UL +
      (unsigned long)time.seconds;
    return totalSeconds * 1000UL;
  }

  unsigned long remainingDelayMs(const DelayTimerRuntime& timer) const {
    unsigned long elapsedMs = millis() - timer.startedAt;
    return elapsedMs >= timer.durationMs ? 0 : timer.durationMs - elapsedMs;
  }

  unsigned long msToSeconds(unsigned long ms) const {
    return (ms + 999UL) / 1000UL;
  }

  String buildDelayValueJson(
    OpenLinkAction action,
    bool targetAction,
    bool hasTime,
    unsigned long remainingMs
  ) {
    DynamicJsonDocument doc(256);
    JsonObject root = doc.to<JsonObject>();
    root["action"] = (int)action;
    JsonObject val = root.createNestedObject("val");
    val["action"] = targetAction;

    if (hasTime) {
      unsigned long totalSeconds = msToSeconds(remainingMs);
      JsonObject time = val.createNestedObject("time");
      time["hours"] = (int)(totalSeconds / 3600UL);
      time["minutes"] = (int)((totalSeconds % 3600UL) / 60UL);
      time["seconds"] = (int)(totalSeconds % 60UL);
    }

    String json;
    serializeJson(doc, json);
    return json;
  }

  void writeStateValue(JsonObject data, const StateEntry& state) {
    DynamicJsonDocument valueDoc(768);
    DeserializationError error = deserializeJson(valueDoc, state.valueJson);
    if (error) {
      return;
    }

    data[state.id] = valueDoc.as<JsonVariant>();
  }

  void writeNotify(JsonObject data) {
    JsonObject notify = data.createNestedObject(FIELD_NOTIFY);
    notify["type"] = notifyType;
    notify["message"] = notifyMessage;
  }
};
