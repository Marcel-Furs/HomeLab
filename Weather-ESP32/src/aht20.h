#pragma once

struct Aht20Reading {
  bool ok;
  float temperatureC;
  float humidityPct;
};

// Starts I2C and the AHT20 (address 0x38). Returns false if the sensor does not respond.
bool aht20Init();

// Reads temperature and humidity. ok == false if the read failed.
Aht20Reading aht20Read();
