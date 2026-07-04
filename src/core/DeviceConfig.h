#pragma once

#include <Arduino.h>

namespace openlink_iot {
static constexpr uint16_t DISCOVERY_RX_PORT = 2300;
static constexpr uint16_t DISCOVERY_TX_PORT = 2301;
static constexpr const char* MQTT_COMMAND_TOPIC = "@msg/cmd";
static constexpr const char* MQTT_SHADOW_UPDATE_TOPIC = "@shadow/data/update";
static constexpr const char* POWER_COMPONENT_ID = "power";
static constexpr const char* DEFAULT_MQTT_HOST = "mqtt.netpie.io";
static constexpr const char* DEFAULT_DEVICE_NAME = "ESP Device";
static constexpr const char* DEFAULT_AP_SSID = "OPENLINK_SETUP";
static constexpr uint16_t TCP_PORT = 5000;
static constexpr size_t MAX_PAYLOAD_BYTES = 2048;
static constexpr unsigned long MQTT_RECONNECT_MS = 5000;

static inline bool hasText(const char* value) {
  return value != nullptr && value[0] != '\0';
}

static inline const char* textOrDefault(const char* value, const char* fallback) {
  return value != nullptr ? value : fallback;
}
}

static constexpr uint16_t OPENLINK_IOT_DISCOVERY_RX_PORT = openlink_iot::DISCOVERY_RX_PORT;
static constexpr uint16_t OPENLINK_IOT_DISCOVERY_TX_PORT = openlink_iot::DISCOVERY_TX_PORT;
static constexpr const char* OPENLINK_IOT_MQTT_COMMAND_TOPIC = openlink_iot::MQTT_COMMAND_TOPIC;
static constexpr const char* OPENLINK_IOT_MQTT_SHADOW_UPDATE_TOPIC = openlink_iot::MQTT_SHADOW_UPDATE_TOPIC;
static constexpr const char* OPENLINK_IOT_POWER_COMPONENT_ID = openlink_iot::POWER_COMPONENT_ID;
static constexpr uint16_t OPENLINK_IOT_TCP_PORT = openlink_iot::TCP_PORT;
static constexpr size_t OPENLINK_IOT_MAX_PAYLOAD_BYTES = openlink_iot::MAX_PAYLOAD_BYTES;
static constexpr unsigned long OPENLINK_IOT_MQTT_RECONNECT_MS = openlink_iot::MQTT_RECONNECT_MS;

enum OpenLinkNotifyType : uint8_t {
  OPENLINK_NOTIFY_INFO = 0,
  OPENLINK_NOTIFY_WARNING = 1,
  OPENLINK_NOTIFY_ERROR = 2,
};

enum class OpenLinkDeviceType : uint8_t {
  plug = 0,
  light = 1,
  fan = 2,
  farm = 3,
  home = 4,
  sequrity = 5,
  unknow = 6,
};

static constexpr OpenLinkDeviceType DEFAULT_DEVICE_TYPE = OpenLinkDeviceType::unknow;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_PLUG = OpenLinkDeviceType::plug;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_LIGHT = OpenLinkDeviceType::light;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_FAN = OpenLinkDeviceType::fan;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_FARM = OpenLinkDeviceType::farm;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_HOME = OpenLinkDeviceType::home;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_SEQURITY = OpenLinkDeviceType::sequrity;
static constexpr OpenLinkDeviceType OPENLINK_DEVICE_UNKNOW = OpenLinkDeviceType::unknow;

class MqttConfig {
public:
  const char* host = openlink_iot::DEFAULT_MQTT_HOST;
  uint16_t port = 1883;
  const char* clientId = "";
  const char* token = "";
  const char* secret = "";

  MqttConfig() = default;

  // String pointers must outlive this config object; values are referenced, not copied.
  explicit MqttConfig(
    const char* clientId,
    const char* token,
    const char* secret = "",
    const char* host = openlink_iot::DEFAULT_MQTT_HOST,
    uint16_t port = 1883
  )
    : host(openlink_iot::textOrDefault(host, openlink_iot::DEFAULT_MQTT_HOST)),
      port(port),
      clientId(openlink_iot::textOrDefault(clientId, "")),
      token(openlink_iot::textOrDefault(token, "")),
      secret(openlink_iot::textOrDefault(secret, "")) {}

  MqttConfig(
    const char* host,
    uint16_t port,
    const char* clientId,
    const char* token,
    const char* secret = ""
  )
    : host(openlink_iot::textOrDefault(host, openlink_iot::DEFAULT_MQTT_HOST)),
      port(port),
      clientId(openlink_iot::textOrDefault(clientId, "")),
      token(openlink_iot::textOrDefault(token, "")),
      secret(openlink_iot::textOrDefault(secret, "")) {}

  bool hasRequiredCredentials() const {
    return openlink_iot::hasText(clientId) && openlink_iot::hasText(token);
  }

  bool isValid() const {
    return openlink_iot::hasText(host) && port > 0;
  }
};

class DeviceConfig {
public:
  const char* name = openlink_iot::DEFAULT_DEVICE_NAME;
  OpenLinkDeviceType type = DEFAULT_DEVICE_TYPE;
  const char* apSsid = openlink_iot::DEFAULT_AP_SSID;
  bool powerButton = false;
  MqttConfig mqtt;

  DeviceConfig() = default;

  // String pointers must outlive this config object; values are referenced, not copied.
  explicit DeviceConfig(
    const char* name,
    OpenLinkDeviceType type = DEFAULT_DEVICE_TYPE,
    const char* apSsid = openlink_iot::DEFAULT_AP_SSID
  )
    : name(openlink_iot::textOrDefault(name, openlink_iot::DEFAULT_DEVICE_NAME)),
      type(type),
      apSsid(openlink_iot::textOrDefault(apSsid, openlink_iot::DEFAULT_AP_SSID)) {}

  DeviceConfig(
    const char* name,
    const MqttConfig& mqtt,
    OpenLinkDeviceType type = DEFAULT_DEVICE_TYPE,
    const char* apSsid = openlink_iot::DEFAULT_AP_SSID
  )
    : name(openlink_iot::textOrDefault(name, openlink_iot::DEFAULT_DEVICE_NAME)),
      type(type),
      apSsid(openlink_iot::textOrDefault(apSsid, openlink_iot::DEFAULT_AP_SSID)),
      mqtt(mqtt) {}

  bool isValid() const {
    return openlink_iot::hasText(name)
      && openlink_iot::hasText(apSsid)
      && mqtt.isValid();
  }

  static DeviceConfig defaultDevice() {
    return DeviceConfig();
  }
};
