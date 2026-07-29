#pragma once

#include <ArduinoMqttClient.h>
#include "../core/DeviceCommandRouter.h"
#include "../platform/PlatformCompat.h"

class MqttClientManager {
public:
  void setDebug(bool enabled) {
    debugEnabled = enabled;
  }

  void begin(const DeviceConfig& deviceConfig, DeviceCommandRouter& commandRouter, DeviceControlState& sharedState) {
    config = &deviceConfig;
    router = &commandRouter;
    controlState = &sharedState;
    activeInstance = this;

    if (hasConfig()) {
      mqttClient.setId(config->mqtt.clientId);
      mqttClient.setUsernamePassword(config->mqtt.token, config->mqtt.secret);
    }
    mqttClient.onMessage(MqttClientManager::onMessage);
  }

  void loop() {
    if (config == nullptr || router == nullptr || !hasConfig() || WiFi.status() != WL_CONNECTED) {
      return;
    }

    if (!mqttClient.connected()) {
      connect();
      return;
    }

    mqttClient.poll();
  }

  void publishStatus() {
    if (!mqttClient.connected()) {
      return;
    }

    DynamicJsonDocument doc(256);
    JsonObject data = doc.createNestedObject("data");
    JsonObject stat = data.createNestedObject("stat");
    stat["wifiRssi"] = WiFi.RSSI();

    String payload;
    serializeJson(doc, payload);
    publishMessage(OPENLINK_IOT_MQTT_SHADOW_UPDATE_TOPIC, payload);
  }

  void publishState(const char* componentId = nullptr) {
    if (controlState == nullptr || !mqttClient.connected()) {
      return;
    }

    publishMessage(OPENLINK_IOT_MQTT_SHADOW_UPDATE_TOPIC, controlState->buildShadowDataJson(componentId));
  }

private:
  WiFiClient wifiClient;
  MqttClient mqttClient = MqttClient(wifiClient);
  const DeviceConfig* config = nullptr;
  DeviceCommandRouter* router = nullptr;
  DeviceControlState* controlState = nullptr;
  unsigned long lastConnectAttempt = 0;
  bool debugEnabled = false;

  static MqttClientManager* activeInstance;

  static void onMessage(int messageSize) {
    if (activeInstance != nullptr) {
      activeInstance->handleMessage(messageSize);
    }
  }

  bool hasConfig() const {
    return config != nullptr && config->mqtt.isValid() && config->mqtt.hasRequiredCredentials();
  }

  void connect() {
    unsigned long now = millis();
    if (now - lastConnectAttempt < OPENLINK_IOT_MQTT_RECONNECT_MS) {
      return;
    }
    lastConnectAttempt = now;

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT connecting to ");
      Serial.print(config->mqtt.host);
      Serial.print(":");
      Serial.println(config->mqtt.port);
    }

    if (!mqttClient.connect(config->mqtt.host, config->mqtt.port)) {
      log("MQTT connect failed");
      return;
    }

    log("MQTT connected");
    mqttClient.subscribe(OPENLINK_IOT_MQTT_COMMAND_TOPIC);
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT subscribed ");
      Serial.println(OPENLINK_IOT_MQTT_COMMAND_TOPIC);
    }
  }

  void handleMessage(int messageSize) {
    String topic = mqttClient.messageTopic();
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT receive topic=");
      Serial.print(topic);
      Serial.print(" bytes=");
      Serial.println(messageSize);
    }

    if (topic != OPENLINK_IOT_MQTT_COMMAND_TOPIC) {
      log("MQTT ignored message from unexpected topic");
      drainMessage();
      return;
    }

    if (messageSize <= 0 || messageSize > (int)OPENLINK_IOT_MAX_PAYLOAD_BYTES) {
      log("MQTT ignored invalid message size");
      drainMessage();
      return;
    }

    uint8_t* buffer = (uint8_t*)malloc(messageSize);
    if (buffer == nullptr) {
      log("MQTT receive buffer allocation failed");
      drainMessage();
      return;
    }

    int bytesRead = 0;
    while (mqttClient.available() && bytesRead < messageSize) {
      buffer[bytesRead++] = (uint8_t)mqttClient.read();
    }

    handleFrame(buffer, bytesRead);
    free(buffer);
  }

  void drainMessage() {
    while (mqttClient.available()) {
      mqttClient.read();
    }
  }

  void handleFrame(const uint8_t* buffer, int length) {
    if (length < 1) {
      return;
    }

    uint8_t passwordLength = buffer[0];
    int commandOffset = 1 + passwordLength;
    if (length < commandOffset) {
      return;
    }

    String password;
    password.reserve(passwordLength);
    for (int i = 0; i < passwordLength; i++) {
      password += (char)buffer[1 + i];
    }

    String command;
    command.reserve(length - commandOffset);
    for (int i = commandOffset; i < length; i++) {
      command += (char)buffer[i];
    }
    command.trim();

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT command ");
      Serial.println(command);
    }

#if defined(OPENLINK_IOT_DEBUG_SECRET)
    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT password: ");
      Serial.println(password);
    }
#endif

    String response = router->handleTextCommand(command, password);
    if (response.startsWith("{\"data\":")) {
      publishMessage(OPENLINK_IOT_MQTT_SHADOW_UPDATE_TOPIC, response);
    }
  }

  void publishMessage(const char* topic, const String& payload) {
    if (!mqttClient.connected()) {
      return;
    }

    if (debugEnabled) {
      Serial.print("OpenLinkIoT debug: MQTT publish topic=");
      Serial.print(topic);
      Serial.print(" bytes=");
      Serial.println(payload.length());
    }

    mqttClient.beginMessage(topic);
    mqttClient.print(payload);
    mqttClient.endMessage();
  }

  void log(const char* message) {
    if (!debugEnabled) {
      return;
    }

    Serial.print("OpenLinkIoT debug: ");
    Serial.println(message);
  }
};
