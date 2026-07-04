#pragma once

#include "core/DeviceConfig.h"
#include "core/DeviceControlState.h"
#include "core/DeviceCommandRouter.h"
#include "components/ComponentCatalog.h"
#include "transport/WifiProvisioning.h"
#include "transport/UdpDiscovery.h"
#include "transport/TcpDirectServer.h"
#include "transport/MqttClientManager.h"

#if defined(ESP32)
  #include "platform/StorageESP32.h"
#elif defined(ESP8266)
  #include "platform/StorageESP8266.h"
#endif

class OpenLinkIoT {
public:
  bool begin(const DeviceConfig& deviceConfig) {
    config = deviceConfig;

    if (!storage.begin()) {
      return false;
    }

    wifi.begin(config, storage);
    warnInvalidPowerButtonConfig();
    controlState.begin(catalog);
    router.begin(config, storage, controlState, catalog);
    udp.begin(config, storage);
    tcp.begin(OPENLINK_IOT_TCP_PORT, router);
    mqtt.begin(config, router, controlState);
    return true;
  }

  void loop() {
    tcp.loop();
    mqtt.loop();
    udp.loop();
    handlePendingWifiReconnect();

    String changedComponentId;
    controlState.updateDelayTimers(changedComponentId);
  }

  DeviceControlState& state() {
    return controlState;
  }

  ComponentCatalog& components() {
    return catalog;
  }

  void sendNotify(uint8_t type, const char* message) {
    controlState.setNotify((uint8_t)type, message);
  }

  void setNotify(uint8_t type, const char* message) {
    controlState.setNotify((uint8_t)type, message);
  }

  void publishState(const char* componentId = nullptr) {
    mqtt.publishState(componentId);
  }

  bool addSwitchComponent(const SwitchComponent& component) {
    return catalog.addSwitch(component);
  }

  bool addButtonGroupComponent(const ButtonGroupComponent& component) {
    return catalog.addButtonGroup(component);
  }

  bool addDelayTimerComponent(const DelayTimerComponent& component) {
    return catalog.addDelayTimer(component);
  }

  bool addTextFieldComponent(const TextFieldComponent& component) {
    return catalog.addTextField(component);
  }

  bool addCustomComponent(const CustomComponent& component) {
    return catalog.addComponent(component);
  }

  bool getSwitchState(const char* componentId, bool& value) const {
    return controlState.getSwitchState(componentId, value);
  }

  bool setSwitchState(const char* componentId, bool value, bool publish = false) {
    if (!controlState.setSwitchState(componentId, value)) {
      return false;
    }
    publishComponentState(componentId, publish);
    return true;
  }

  bool getButtonGroupState(const char* componentId, int& value) const {
    return controlState.getButtonGroupState(componentId, value);
  }

  bool setButtonGroupState(const char* componentId, int value, bool publish = false) {
    if (!controlState.setButtonGroupState(componentId, value)) {
      return false;
    }
    publishComponentState(componentId, publish);
    return true;
  }

  bool getDelayTimerState(const char* componentId, OpenLinkDelayTimerValue& value) const {
    return controlState.getDelayTimerState(componentId, value);
  }

  bool setDelayTimerState(const char* componentId, const OpenLinkDelayTimerValue& value, bool publish = false) {
    if (!controlState.setDelayTimerState(componentId, value)) {
      return false;
    }
    publishComponentState(componentId, publish);
    return true;
  }

  bool getTextFieldState(const char* componentId, String& value) const {
    return controlState.getTextFieldState(componentId, value);
  }

  bool setTextFieldState(const char* componentId, const String& value, bool publish = false) {
    if (!controlState.setTextFieldState(componentId, value)) {
      return false;
    }
    publishComponentState(componentId, publish);
    return true;
  }

  bool getComponentStateJson(const char* componentId, String& valueJson) const {
    return controlState.getComponentStateJson(componentId, valueJson);
  }

  bool setComponentStateJson(const char* componentId, const String& valueJson, bool publish = false) {
    if (!controlState.setComponentStateJson(componentId, valueJson)) {
      return false;
    }
    publishComponentState(componentId, publish);
    return true;
  }

  void resetConfig() {
    storage.clearNamespace("wifi");
    storage.clearNamespace("device");
  }

private:
  DeviceConfig config;
#if defined(ESP32)
  StorageESP32 storage;
#elif defined(ESP8266)
  StorageESP8266 storage;
#endif
  WifiProvisioning wifi;
  UdpDiscovery udp;
  ComponentCatalog catalog;
  DeviceControlState controlState;
  DeviceCommandRouter router;
  TcpDirectServer tcp;
  MqttClientManager mqtt;

  void publishComponentState(const char* componentId, bool publish) {
    if (publish) {
      mqtt.publishState(componentId);
    }
  }

  void warnInvalidPowerButtonConfig() {
    if (!config.powerButton) {
      return;
    }

    const ComponentDefinition* component = catalog.find(OPENLINK_IOT_POWER_COMPONENT_ID);
    if (component == nullptr) {
      Serial.println("OpenLinkIoT warning: config.powerButton requires a SwitchComponent with id \"power\".");
      return;
    }

    if (component->uiid != OPENLINK_UI_SWITCH) {
      Serial.println("OpenLinkIoT warning: config.powerButton is ignored because component \"power\" is not a SwitchComponent.");
    }
  }

  void handlePendingWifiReconnect() {
    String ssid;
    String password;
    if (!router.takePendingWifiCredentials(ssid, password)) {
      return;
    }

    wifi.useSavedCredentials(ssid, password);
  }
};
