#include "mqtt.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include <WiFi.h>

#include "secrets.h"

namespace {

constexpr const char* kDeviceId = "weather-esp32";
constexpr const char* kTopicTelemetry = "home/weather-esp32/telemetry";
constexpr const char* kTopicStatus = "home/weather-esp32/status";

constexpr unsigned long kRetryIntervalMs = 5000;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

unsigned long lastAttemptMs = 0;

bool connectMqtt() {
  Serial.printf("Connecting to MQTT %s:%d...\n", MQTT_HOST, MQTT_PORT);

  // Last Will: if the device drops off unexpectedly, the broker publishes "offline" for it
  if (mqtt.connect(kDeviceId, kTopicStatus, 1, true, "offline")) {
    Serial.println("MQTT OK");
    mqtt.publish(kTopicStatus, "online", true);
    return true;
  }

  Serial.printf("MQTT failed, state=%d\n", mqtt.state());
  return false;
}

}  // namespace

void mqttInit() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  if (WiFi.status() == WL_CONNECTED) {
    connectMqtt();
  }
  lastAttemptMs = millis();
}

void mqttMaintain() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  unsigned long now = millis();
  if (now - lastAttemptMs >= kRetryIntervalMs) {
    lastAttemptMs = now;
    connectMqtt();
  }
}

bool mqttConnected() {
  return mqtt.connected();
}

void mqttPublishReading(const Aht20Reading& r) {
  JsonDocument doc;
  doc["device_id"] = kDeviceId;
  doc["temp_c"] = round(r.temperatureC * 100.0) / 100.0;
  doc["humidity_pct"] = round(r.humidityPct * 100.0) / 100.0;
  doc["rssi_dbm"] = WiFi.RSSI();
  doc["uptime_s"] = millis() / 1000;

  char payload[256];
  serializeJson(doc, payload);

  bool ok = mqtt.publish(kTopicTelemetry, payload);
  Serial.printf("Publish %s: %s\n", ok ? "OK" : "FAILED", payload);
}
