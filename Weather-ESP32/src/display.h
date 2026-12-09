#pragma once

// LCD 16x2 with an I2C backpack (PCF8574). Shares the I2C bus with the AHT20,
// so call it after aht20Init().
void displayInit();

// Shows temperature and humidity on the two lines.
void displayReading(float temperatureC, float humidityPct);

// Shows an error message on the second line.
void displayError(const char* message);
