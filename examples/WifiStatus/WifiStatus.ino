#include <OpenLinkIoT.h>

OpenLinkIoT device;

wl_status_t lastWifiStatus = WL_NO_SHIELD;
bool lastApMode = false;
unsigned long lastStatusCheckAt = 0;

const unsigned long WIFI_STATUS_INTERVAL_MS = 1000;

const char* wifiStatusName(wl_status_t status) {
  switch (status) {
    case WL_IDLE_STATUS:
      return "idle";
    case WL_NO_SSID_AVAIL:
      return "ssid not available";
    case WL_SCAN_COMPLETED:
      return "scan completed";
    case WL_CONNECTED:
      return "connected";
    case WL_CONNECT_FAILED:
      return "connect failed";
    case WL_CONNECTION_LOST:
      return "connection lost";
    case WL_DISCONNECTED:
      return "disconnected";
    default:
      return "unknown";
  }
}

bool isWifiApMode() {
#if defined(ESP32)
  wifi_mode_t mode = WiFi.getMode();
  return mode == WIFI_MODE_AP || mode == WIFI_MODE_APSTA;
#else
  WiFiMode_t mode = WiFi.getMode();
  return mode == WIFI_AP || mode == WIFI_AP_STA;
#endif
}

void printWifiStatus(wl_status_t status, bool apMode) {
  Serial.print("WiFi mode: ");
  Serial.println(apMode ? "AP setup" : "STA");

  Serial.print("WiFi status: ");
  Serial.println(wifiStatusName(status));

  if (apMode) {
    Serial.print("Setup AP SSID: ");
    Serial.println(WiFi.softAPSSID());
    Serial.print("Setup AP IP: ");
    Serial.println(WiFi.softAPIP());
    return;
  }

  if (status == WL_CONNECTED) {
    Serial.print("SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("RSSI: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  }
}

void watchWifiStatus() {
  unsigned long now = millis();
  if (now - lastStatusCheckAt < WIFI_STATUS_INTERVAL_MS) {
    return;
  }
  lastStatusCheckAt = now;

  wl_status_t currentStatus = WiFi.status();
  bool currentApMode = isWifiApMode();

  if (currentStatus == lastWifiStatus && currentApMode == lastApMode) {
    return;
  }

  lastWifiStatus = currentStatus;
  lastApMode = currentApMode;
  printWifiStatus(currentStatus, currentApMode);
}

void handleSerialResetCommand() {
  if (!Serial.available()) {
    return;
  }

  String command = Serial.readStringUntil('\n');
  command.trim();

  if (command.equalsIgnoreCase("reset")) {
    Serial.println("Serial reset command received: clearing WiFi and device config");
    device.resetConfig();
    Serial.println("Reset complete. Restart the board to use the default setup mode.");
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Type reset in Serial Monitor to clear WiFi and device config.");

  DeviceConfig config("WiFi Status", OpenLinkDeviceType::unknow);
  config.mqtt.clientId = "your_netpie_client_id";
  config.mqtt.token = "your_netpie_token";

  device.setDebug(true);
  device.begin(config);

  lastWifiStatus = WiFi.status();
  lastApMode = isWifiApMode();
  printWifiStatus(lastWifiStatus, lastApMode);
}

void loop() {
  device.loop();
  watchWifiStatus();
  handleSerialResetCommand();
}
