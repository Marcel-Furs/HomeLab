#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

#include "aht20.h"
#include "display.h"
#include "secrets.h"

const int ledPin = 5;

const char* DEVICE_ID = "weather-esp32";
const char* TOPIC_TELEMETRY = "home/weather-esp32/telemetry";
const char* TOPIC_STATUS = "home/weather-esp32/status";

const unsigned long READ_INTERVAL_MS = 1000;
const unsigned long PUBLISH_INTERVAL_MS = 10000;
const unsigned long MQTT_RETRY_INTERVAL_MS = 5000;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);

Aht20Reading lastReading;
bool hasReading = false;

unsigned long lastReadMs = 0;
unsigned long lastPublishMs = 0;
unsigned long lastMqttAttemptMs = 0;

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  Serial.print("Connecting to WiFi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("WiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
  } else {
    Serial.println("WiFi not connected yet, retrying in background");
  }
}

bool connectMqtt() {
  Serial.printf("Connecting to MQTT %s:%d...\n", MQTT_HOST, MQTT_PORT);

  // Last Will: if the device drops off unexpectedly, the broker publishes "offline" for it
  if (mqtt.connect(DEVICE_ID, TOPIC_STATUS, 1, true, "offline")) {
    Serial.println("MQTT OK");
    mqtt.publish(TOPIC_STATUS, "online", true);
    return true;
  }

  Serial.printf("MQTT failed, state=%d\n", mqtt.state());
  return false;
}

void maintainMqtt() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  if (mqtt.connected()) {
    mqtt.loop();
    return;
  }

  unsigned long now = millis();
  if (now - lastMqttAttemptMs >= MQTT_RETRY_INTERVAL_MS) {
    lastMqttAttemptMs = now;
    connectMqtt();
  }
}

void publishReading(const Aht20Reading& r) {
  JsonDocument doc;
  doc["device_id"] = DEVICE_ID;
  doc["temp_c"] = round(r.temperatureC * 100.0) / 100.0;
  doc["humidity_pct"] = round(r.humidityPct * 100.0) / 100.0;
  doc["rssi_dbm"] = WiFi.RSSI();
  doc["uptime_s"] = millis() / 1000;

  char payload[256];
  serializeJson(doc, payload);

  bool ok = mqtt.publish(TOPIC_TELEMETRY, payload);
  Serial.printf("Publish %s: %s\n", ok ? "OK" : "FAILED", payload);
}

void setup() {
  pinMode(ledPin, OUTPUT);
  Serial.begin(115200);

  if (aht20Init()) {
    Serial.println("AHT20 OK");
  } else {
    Serial.println("AHT20 NOT OK");
  }
  displayInit();

  connectWifi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  if (WiFi.status() == WL_CONNECTED) {
    connectMqtt();
  }
  lastMqttAttemptMs = millis();
}

void loop() {
  maintainMqtt();

  unsigned long now = millis();

  if (now - lastReadMs >= READ_INTERVAL_MS) {
    lastReadMs = now;

    Aht20Reading r = aht20Read();
    if (r.ok) {
      Serial.printf("Temperature: %.2f C, Humidity: %.2f %%\n", r.temperatureC, r.humidityPct);
      displayReading(r.temperatureC, r.humidityPct);
      lastReading = r;
      hasReading = true;
    } else {
      Serial.println("Error reading AHT20");
      displayError("Sensor error");
      hasReading = false;
    }
  }

  if (now - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = now;
    if (hasReading && mqtt.connected()) {
      publishReading(lastReading);
    }
  }
}