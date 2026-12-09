#include <Arduino.h>

#include "aht20.h"
#include "display.h"

const int ledPin = 5;

void setup() {
  pinMode(ledPin, OUTPUT);

  Serial.begin(115200);
  if (aht20Init()) {
    Serial.println("AHT20 OK");
  } else {
    Serial.println("AHT20 NOT OK");
  }
  displayInit();
}

void loop() {
  // put your main code here, to run repeatedly:
  Aht20Reading r = aht20Read();
  if (r.ok) {
    Serial.printf("Temperature: %.2f C, Humidity: %.2f %%\n", r.temperatureC, r.humidityPct);
    displayReading(r.temperatureC, r.humidityPct);
  } else {
    Serial.println("Error reading AHT20");
    displayError("Sensor error");
  }
  delay(1000);  // 1 odczyt na sekunde - czytelny ekran i brak nagrzewania czujnika

  //digitalWrite(ledPin, HIGH);   // turn the LED on (HIGH is the voltage level)
  //delay(1000);                  // wait for a second
  //digitalWrite(ledPin, LOW);    // turn the LED off
  //delay(5000);                  // wait for a second
}

// put function definitions here:
int myFunction(int x, int y) {
  return x + y;
}