#include "OpenLinkIoT.h"

MqttClientManager* MqttClientManager::activeInstance = nullptr;

void OpenLinkIoT::setDebug(bool enabled) {
  debugEnabled = enabled;
  wifi.setDebug(enabled);
  udp.setDebug(enabled);
  tcp.setDebug(enabled);
  mqtt.setDebug(enabled);
}

void OpenLinkIoT::debug(bool enabled) {
  setDebug(enabled);
}

bool OpenLinkIoT::isDebugEnabled() const {
  return debugEnabled;
}

bool OpenLinkIoT::begin(const DeviceConfig& deviceConfig) {
  config = deviceConfig;

  if (!storage.begin()) {
    return false;
  }

  setDebug(debugEnabled);
  wifi.begin(config, storage);
  lastWifiStatus = WiFi.status();
  warnInvalidPowerButtonConfig();
  controlState.begin(catalog);
  router.begin(config, storage, controlState, catalog);
  udp.begin(config, storage);
  tcp.begin(OPENLINK_IOT_TCP_PORT, router);
  mqtt.begin(config, router, controlState);
  return true;
}

void OpenLinkIoT::loop() {
  tcp.loop();
  mqtt.loop();
  udp.loop();
  handlePendingWifiReconnect();
  logWifiStatusChange();

  String changedComponentId;
  controlState.updateDelayTimers(changedComponentId);
}

DeviceControlState& OpenLinkIoT::state() {
  return controlState;
}

ComponentCatalog& OpenLinkIoT::components() {
  return catalog;
}

void OpenLinkIoT::sendNotify(uint8_t type, const char* message) {
  controlState.setNotify((uint8_t)type, message);
}

void OpenLinkIoT::setNotify(uint8_t type, const char* message) {
  controlState.setNotify((uint8_t)type, message);
}

void OpenLinkIoT::publishState(const char* componentId) {
  mqtt.publishState(componentId);
}

bool OpenLinkIoT::addSwitchComponent(const SwitchComponent& component) {
  return catalog.addSwitch(component);
}

bool OpenLinkIoT::addButtonGroupComponent(const ButtonGroupComponent& component) {
  return catalog.addButtonGroup(component);
}

bool OpenLinkIoT::addDelayTimerComponent(const DelayTimerComponent& component) {
  return catalog.addDelayTimer(component);
}

bool OpenLinkIoT::addTextFieldComponent(const TextFieldComponent& component) {
  return catalog.addTextField(component);
}

bool OpenLinkIoT::addCustomComponent(const CustomComponent& component) {
  return catalog.addComponent(component);
}

bool OpenLinkIoT::getState(const char* componentId, OpenLinkComponentValue& value) const {
  return controlState.getState(componentId, value);
}

bool OpenLinkIoT::setState(const char* componentId, const OpenLinkComponentValue& value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::getState(const char* componentId, bool& value) const {
  return controlState.getState(componentId, value);
}

bool OpenLinkIoT::setState(const char* componentId, bool value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::getState(const char* componentId, int& value) const {
  return controlState.getState(componentId, value);
}

bool OpenLinkIoT::setState(const char* componentId, int value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::getState(const char* componentId, OpenLinkDelayTimerValue& value) const {
  return controlState.getState(componentId, value);
}

bool OpenLinkIoT::setState(const char* componentId, const OpenLinkDelayTimerValue& value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::getState(const char* componentId, String& value) const {
  return controlState.getState(componentId, value);
}

bool OpenLinkIoT::setState(const char* componentId, const String& value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::setState(const char* componentId, const char* value, bool publish) {
  if (!controlState.setState(componentId, value)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

bool OpenLinkIoT::getComponentStateJson(const char* componentId, String& valueJson) const {
  return controlState.getComponentStateJson(componentId, valueJson);
}

bool OpenLinkIoT::setComponentStateJson(const char* componentId, const String& valueJson, bool publish) {
  if (!controlState.setComponentStateJson(componentId, valueJson)) {
    return false;
  }
  publishComponentState(componentId, publish);
  return true;
}

void OpenLinkIoT::resetConfig() {
  storage.clearNamespace("wifi");
  storage.clearNamespace("device");
}

void OpenLinkIoT::publishComponentState(const char* componentId, bool publish) {
  if (publish) {
    mqtt.publishState(componentId);
  }
}

void OpenLinkIoT::warnInvalidPowerButtonConfig() {
  if (!debugEnabled || !config.powerButton) {
    return;
  }

  const ComponentDefinition* component = catalog.find(OPENLINK_IOT_POWER_COMPONENT_ID);
  if (component == nullptr) {
    Serial.println("OpenLinkIoT debug: warning!! config.powerButton requires a SwitchComponent with id \"power\".");
    return;
  }

  if (component->uiid != OPENLINK_UI_SWITCH) {
    Serial.println("OpenLinkIoT debug: warning!! config.powerButton is ignored because component \"power\" is not a SwitchComponent.");
  }
}

void OpenLinkIoT::handlePendingWifiReconnect() {
  String ssid;
  String password;
  if (!router.takePendingWifiCredentials(ssid, password)) {
    return;
  }

  if (debugEnabled) {
    Serial.print("OpenLinkIoT debug: WiFi reconnect requested ssid=");
    Serial.println(ssid);
  }
  wifi.useSavedCredentials(ssid, password);
  lastWifiStatus = WiFi.status();
  logWifiStatus("WiFi status", lastWifiStatus);
}

const char* OpenLinkIoT::wifiStatusName(wl_status_t status) const {
  switch (status) {
    case WL_IDLE_STATUS:
      return "idle";
    case WL_NO_SSID_AVAIL:
      return "ssid_not_available";
    case WL_SCAN_COMPLETED:
      return "scan_completed";
    case WL_CONNECTED:
      return "connected";
    case WL_CONNECT_FAILED:
      return "connect_failed";
    case WL_CONNECTION_LOST:
      return "connection_lost";
    case WL_DISCONNECTED:
      return "disconnected";
    default:
      return "unknown";
  }
}

void OpenLinkIoT::logWifiStatus(const char* label, wl_status_t status) {
  if (!debugEnabled) {
    return;
  }

  Serial.print("OpenLinkIoT debug: ");
  Serial.print(label);
  Serial.print(" ");
  Serial.println(wifiStatusName(status));
}

void OpenLinkIoT::logWifiStatusChange() {
  if (!debugEnabled) {
    return;
  }

  wl_status_t currentStatus = WiFi.status();
  if (currentStatus == lastWifiStatus) {
    return;
  }

  lastWifiStatus = currentStatus;
  logWifiStatus("WiFi status changed", currentStatus);
  if (currentStatus == WL_CONNECTED) {
    Serial.print("OpenLinkIoT debug: WiFi IP ");
    Serial.println(WiFi.localIP());
    Serial.print("OpenLinkIoT debug: WiFi RSSI ");
    Serial.println(WiFi.RSSI());
  }
}
