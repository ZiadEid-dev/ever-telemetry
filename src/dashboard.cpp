#include "dashboard.h"

#include <LiquidCrystal_I2C.h>
#include <Wire.h>

#include "config.h"

namespace {
LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, 20, 4);
char gMessage[21] = "";
uint32_t gMessageUntil = 0;

// Custom characters 0-5: battery bar cells filled with 0..5 columns.
void createBarChars() {
  for (uint8_t level = 0; level <= 5; level++) {
    uint8_t rows[8];
    const uint8_t bits = (uint8_t)(0x1F << (5 - level)) & 0x1F;
    for (uint8_t i = 0; i < 8; i++) rows[i] = (i == 0 || i == 7) ? 0x1F : bits;  // outlined cell
    lcd.createChar(level, rows);
  }
}

// Write exactly 20 characters so old text never remains on the line.
void printLine(uint8_t row, const char* text) {
  char line[21];
  snprintf(line, sizeof(line), "%-20s", text);
  lcd.setCursor(0, row);
  lcd.print(line);
}

int roundInt(float v) { return (int)(v + (v >= 0 ? 0.5f : -0.5f)); }
}  // namespace

void dashboardBegin() {
  Wire.setSDA(PIN_I2C_SDA);
  Wire.setSCL(PIN_I2C_SCL);
  Wire.begin();
  lcd.init();
  lcd.backlight();
  createBarChars();
}

void dashboardSplash() {
  printLine(0, "  EVER  Rally Team");
  printLine(1, " Control & Telemetry");
  printLine(2, "   STM32 Black Pill");
  printLine(3, "    starting...");
}

void dashboardMessage(const char* text, uint32_t durationMs) {
  strncpy(gMessage, text, sizeof(gMessage) - 1);
  gMessageUntil = millis() + durationMs;
}

void dashboardShow(const DashboardData& d) {
  char buf[64];

  // Row 0: speed + boost
  char boost[24];
  const uint32_t tenths = (d.boostRemainingMs + 50) / 100;
  switch (d.boost) {
    case ever::BoostState::Active:
      snprintf(boost, sizeof(boost), "BOOST %lu.%lus", (unsigned long)(tenths / 10), (unsigned long)(tenths % 10));
      break;
    case ever::BoostState::Cooldown:
      snprintf(boost, sizeof(boost), "COOL  %3lus", (unsigned long)((d.boostRemainingMs + 999) / 1000));
      break;
    default:
      snprintf(boost, sizeof(boost), "BOOST READY");
  }
  snprintf(buf, sizeof(buf), "%3d km/h %11s", roundInt(d.speedKmh), boost);
  printLine(0, buf);

  // Row 1: battery percent + 10-cell bar (50 steps of 2 %)
  const int soc = roundInt(d.socPercent);
  snprintf(buf, sizeof(buf), "BAT %3d%% ", soc);
  lcd.setCursor(0, 1);
  lcd.print(buf);
  int steps = soc / 2;
  for (int cell = 0; cell < 10; cell++) {
    const int fill = steps >= 5 ? 5 : (steps > 0 ? steps : 0);
    lcd.write((uint8_t)fill);
    steps -= 5;
  }
  lcd.print(' ');

  // Row 2: range + battery temperature
  const int range10 = roundInt(d.rangeKm * 10);
  if (d.battTempC < -50)
    snprintf(buf, sizeof(buf), "RNG %3d.%dkm  T --", range10 / 10, range10 % 10);
  else
    snprintf(buf, sizeof(buf), "RNG %3d.%dkm  T%3dC", range10 / 10, range10 % 10, roundInt(d.battTempC));
  printLine(2, buf);

  // Row 3: warnings take priority, then temporary messages, then electrical data
  if (d.battTempC > BATT_MAX_TEMP_C) {
    const bool blink = (millis() / 400) % 2;
    snprintf(buf, sizeof(buf), blink ? "!! BATT HOT %3dC !!" : "", roundInt(d.battTempC));
    printLine(3, buf);
  } else if ((int32_t)(gMessageUntil - millis()) > 0) {
    printLine(3, gMessage);
  } else {
    const int v10 = roundInt(d.packVolts * 10);
    char log[16];
    if (d.logFileNumber >= 0) snprintf(log, sizeof(log), "LOG%03d", d.logFileNumber);
    else snprintf(log, sizeof(log), "NO SD");
    snprintf(buf, sizeof(buf), "%2d.%dV %4dA  %s", v10 / 10, v10 % 10, roundInt(d.currentA), log);
    printLine(3, buf);
  }
}
