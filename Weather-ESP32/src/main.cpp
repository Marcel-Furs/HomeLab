#include <Arduino.h>

#include "aht20.h"
#include "connect_wifi.h"
#include "display.h"
#include "mqtt.h"

const int ledPin = 5;

const unsigned long READ_INTERVAL_MS = 1000;
const unsigned long PUBLISH_INTERVAL_MS = 10000;

Aht20Reading lastReading;
bool hasReading = false;

unsigned long lastReadMs = 0;
unsigned long lastPublishMs = 0;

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
  mqttInit();
}

void loop() {
  mqttMaintain();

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
    if (hasReading && mqttConnected()) {
      mqttPublishReading(lastReading);
    }
  }
}
