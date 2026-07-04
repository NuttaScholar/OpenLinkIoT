#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>
#include "DeviceConfig.h"
#include "DeviceControlState.h"
#include "DeviceIdentity.h"
#include "DirectProtocolTypes.h"
#include "../components/ComponentCatalog.h"
#include "../platform/Storage.h"
#include "../platform/WifiCompat.h"

class DeviceCommandRouter {
public:
  void begin(
    const DeviceConfig& deviceConfig,
    Storage& deviceStorage,
    DeviceControlState& sharedState,
    const ComponentCatalog& componentCatalog
  ) {
    config = &deviceConfig;
    storage = &deviceStorage;
    controlState = &sharedState;
    catalog = &componentCatalog;
  }

  String handleTextCommand(const String& command, const String& password) {
    if (config == nullptr || storage == nullptr || controlState == nullptr || catalog == nullptr) {
      return buildCommandResultJson("error", command, "router_not_ready");
    }

    if (!isPasswordValid(password)) {
      if (command.startsWith("CTL:")) {
        return controlState->buildShadowDataJson();
      }
      return buildCommandResultJson("error", command, "invalid_password");
    }

    if (command == "GWL") {
      return buildWifiListJson();
    }

    if (command == "GDP") {
      return buildDeviceProfileJson();
    }

    if (command == "VI") {
      return buildCommandResultJson("ok", "VI", "identity_verified");
    }

    if (command == "GST" || command.startsWith("GST:")) {
      return buildStateJson(command);
    }

    if (command.startsWith("SPW:")) {
      return saveDevicePassword(command);
    }

    if (command.startsWith("SWF:")) {
      return saveWifiCredentials(command);
    }

    if (command.startsWith("CTL:")) {
      return handleControlPayload(command.substring(4));
    }

    return buildCommandResultJson("error", command, "unknown_command");
  }

  String handleControlPayload(const String& payload) {
    if (controlState == nullptr) {
      return buildCommandResultJson("error", "CTL", "state_not_ready");
    }

    DynamicJsonDocument doc(2048);
    DeserializationError error = deserializeJson(doc, payload);
    if (error || !doc["data"].is<JsonObject>()) {
      return controlState->buildShadowDataJson();
    }

    JsonObject data = doc["data"].as<JsonObject>();
    if (data.size() == 0) {
      return controlState->buildShadowDataJson();
    }

    for (JsonPair pair : data) {
      const char* componentId = pair.key().c_str();
      JsonVariant value = pair.value();

      if (!controlState->applyComponentCommand(componentId, value)) {
        return controlState->buildShadowDataJson();
      }
    }

    return controlState->buildShadowDataJson();
  }

  String buildDeviceProfileJson() {
    DynamicJsonDocument doc(3072);

    doc["type"] = static_cast<uint8_t>(config->type);
    doc["name"] = config->name;
    doc["mac"] = DeviceIdentity::macAddress();
    doc["powerButton"] = isPowerButtonAvailable() ? 1 : 0;
    doc["hasSetup"] = hasDevicePassword() ? 1 : 0;

    JsonObject mqttConfig = doc.createNestedObject("mqttConfig");
    mqttConfig["host"] = config->mqtt.host;
    mqttConfig["port"] = config->mqtt.port;
    String mqttClientId = strlen(config->mqtt.clientId) > 0
      ? String(config->mqtt.clientId)
      : DeviceIdentity::macAddress();
    mqttConfig["clientId"] = mqttClientId;
    mqttConfig["username"] = "";
    mqttConfig["password"] = config->mqtt.token;

    JsonArray props = doc.createNestedArray("props");
    catalog->writeJson(props);

    String jsonStr;
    serializeJson(doc, jsonStr);
    return jsonStr;
  }

  String buildStateJson(const String& command) {
    if (command == "GST") {
      return controlState->buildShadowDataJson();
    }

    String componentId = command.substring(4);
    componentId.trim();

    if (componentId.length() == 0) {
      return controlState->buildShadowDataJson();
    }

    return controlState->buildShadowDataJson(componentId.c_str());
  }

  bool isPasswordValid(const String& password) {
    if (storage == nullptr) {
      return false;
    }

    String savedPassword = storage->getString("device", "password", "");
    return savedPassword.length() == 0 || savedPassword == password;
  }

  bool hasDevicePassword() {
    if (storage == nullptr) {
      return false;
    }

    return storage->getString("device", "password", "").length() > 0;
  }

  String buildCommandResultJson(const char* status, const String& command, const char* msg) {
    DynamicJsonDocument doc(160);
    doc["status"] = status;
    doc["command"] = command;
    doc["msg"] = msg;

    String jsonStr;
    serializeJson(doc, jsonStr);
    return jsonStr;
  }

  bool takePendingWifiCredentials(String& ssid, String& password) {
    if (!pendingWifiReconnect) {
      return false;
    }

    ssid = pendingWifiSsid;
    password = pendingWifiPassword;
    pendingWifiSsid = "";
    pendingWifiPassword = "";
    pendingWifiReconnect = false;
    return true;
  }

private:
  const DeviceConfig* config = nullptr;
  Storage* storage = nullptr;
  DeviceControlState* controlState = nullptr;
  const ComponentCatalog* catalog = nullptr;
  bool pendingWifiReconnect = false;
  String pendingWifiSsid;
  String pendingWifiPassword;

  bool isPowerButtonAvailable() const {
    if (config == nullptr || catalog == nullptr || !config->powerButton) {
      return false;
    }

    const ComponentDefinition* component = catalog->find(OPENLINK_IOT_POWER_COMPONENT_ID);
    return component != nullptr && component->uiid == OPENLINK_UI_SWITCH;
  }

  String buildWifiListJson() {
    int networkCount = WiFi.scanNetworks();

    DynamicJsonDocument doc(2048);
    JsonArray arr = doc.to<JsonArray>();

    for (int i = 0; i < networkCount; i++) {
      JsonObject obj = arr.createNestedObject();
      obj["SSID"] = WiFi.SSID(i);
      obj["strength"] = WiFi.RSSI(i);
      obj["security"] = !WifiCompat::isOpenNetwork(i);
    }

    String jsonStr;
    serializeJson(doc, jsonStr);
    return jsonStr;
  }

  String saveDevicePassword(const String& command) {
    String password = command.substring(4);
    password.trim();

    if (password.length() == 0) {
      return buildCommandResultJson("error", "SPW", "empty_password");
    }

    if (!storage->putString("device", "password", password)) {
      return buildCommandResultJson("error", "SPW", "storage_error");
    }

    return buildCommandResultJson("ok", "SPW", "password_saved");
  }

  String saveWifiCredentials(const String& command) {
    const int separatorIndex = command.indexOf(',');
    if (separatorIndex < 5) {
      return buildCommandResultJson("error", "SWF", "invalid_wifi_payload");
    }

    String ssid = command.substring(4, separatorIndex);
    String password = command.substring(separatorIndex + 1);
    ssid.trim();
    password.trim();

    if (ssid.length() == 0) {
      return buildCommandResultJson("error", "SWF", "empty_ssid");
    }

    bool ok = storage->putString("wifi", "ssid", ssid);
    ok = storage->putString("wifi", "pass", password) && ok;
    if (!ok) {
      return buildCommandResultJson("error", "SWF", "storage_error");
    }

    pendingWifiSsid = ssid;
    pendingWifiPassword = password;
    pendingWifiReconnect = true;
    return buildCommandResultJson("ok", "SWF", "wifi_saved");
  }
};
