#include "aht20.h"

#include <Adafruit_AHTX0.h>
#include <Wire.h>

namespace {

constexpr int kSdaPin = 21;  // default I2C pins on ESP32 DevKit V1
constexpr int kSclPin = 22;

Adafruit_AHTX0 aht;

}  // namespace

bool aht20Init() {
  Wire.begin(kSdaPin, kSclPin);
  return aht.begin(&Wire);
}

Aht20Reading aht20Read() {
  sensors_event_t humidity, temp;
  if (!aht.getEvent(&humidity, &temp)) {
    return {false, NAN, NAN};
  }
  return {true, temp.temperature, humidity.relative_humidity};
}
