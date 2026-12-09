#include "display.h"

#include <LiquidCrystal_I2C.h>
#include <stdio.h>

namespace {

// Most backpacks use 0x27; some use 0x3F. Change it if the screen stays blank.
constexpr uint8_t kLcdAddress = 0x3F;
constexpr uint8_t kCols = 16;
constexpr uint8_t kRows = 2;

LiquidCrystal_I2C lcd(kLcdAddress, kCols, kRows);

// Writes a whole line, padding with spaces so old text is overwritten
// without calling clear() (which makes the screen flicker).
void printLine(uint8_t row, const char* text) {
  char buf[kCols + 1];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

}  // namespace

void displayInit() {
  lcd.init();
  lcd.backlight();
  printLine(0, "Weather ESP32");
  printLine(1, "Start...");
  delay(2000);
}

void displayReading(float temperatureC, float humidityPct) {
  char line[kCols + 1];
  snprintf(line, sizeof(line), "Temp: %.1f%cC", temperatureC, (char)223);  // 223 = degree sign
  printLine(0, line);
  snprintf(line, sizeof(line), "Humi: %.1f %%", humidityPct);
  printLine(1, line);
}

void displayError(const char* message) {
  printLine(1, message);
}
