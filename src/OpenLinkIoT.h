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
  void setDebug(bool enabled = true);
  void debug(bool enabled = true);
  bool isDebugEnabled() const;

  bool begin(const DeviceConfig& deviceConfig);
  void loop();

  DeviceControlState& state();
  ComponentCatalog& components();

  void sendNotify(uint8_t type, const char* message);
  void setNotify(uint8_t type, const char* message);
  void publishState(const char* componentId = nullptr);

  bool addSwitchComponent(const SwitchComponent& component);
  bool addButtonGroupComponent(const ButtonGroupComponent& component);
  bool addDelayTimerComponent(const DelayTimerComponent& component);
  bool addTextFieldComponent(const TextFieldComponent& component);
  bool addCustomComponent(const CustomComponent& component);

  bool getState(const char* componentId, OpenLinkComponentValue& value) const;
  bool setState(const char* componentId, const OpenLinkComponentValue& value, bool publish = false);
  bool getState(const char* componentId, bool& value) const;
  bool setState(const char* componentId, bool value, bool publish = false);
  bool getState(const char* componentId, int& value) const;
  bool setState(const char* componentId, int value, bool publish = false);
  bool getState(const char* componentId, OpenLinkDelayTimerValue& value) const;
  bool setState(const char* componentId, const OpenLinkDelayTimerValue& value, bool publish = false);
  bool getState(const char* componentId, String& value) const;
  bool setState(const char* componentId, const String& value, bool publish = false);
  bool setState(const char* componentId, const char* value, bool publish = false);

  bool getComponentStateJson(const char* componentId, String& valueJson) const;
  bool setComponentStateJson(const char* componentId, const String& valueJson, bool publish = false);

  void resetConfig();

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
  bool debugEnabled = false;
  wl_status_t lastWifiStatus = WL_IDLE_STATUS;

  void publishComponentState(const char* componentId, bool publish);
  void warnInvalidPowerButtonConfig();
  void handlePendingWifiReconnect();
  const char* wifiStatusName(wl_status_t status) const;
  void logWifiStatus(const char* label, wl_status_t status);
  void logWifiStatusChange();
};
