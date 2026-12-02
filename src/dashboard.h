#pragma once
// Driver display on a 20x4 I2C character LCD.
//
//   +--------------------+
//   | 45 km/h BOOST 3.4s |   speed + boost status
//   |BAT  78% ########   |   battery % + bar
//   |RNG  12.4km  T  31C |   remaining range + battery temperature
//   |52.1V  -18A LOG 003 |   pack voltage, current, log file (or warnings)
//   +--------------------+

#include <Arduino.h>

#include "vehicle.h"

struct DashboardData {
  float speedKmh;
  float socPercent;
  float rangeKm;
  float battTempC;
  float packVolts;
  float currentA;
  ever::BoostState boost;
  uint32_t boostRemainingMs;
  int logFileNumber;   // -1 when no SD card
};

void dashboardBegin();
void dashboardSplash();
void dashboardShow(const DashboardData& d);
/** Show a message on the bottom line for a few seconds (e.g. boost refused). */
void dashboardMessage(const char* text, uint32_t durationMs = 2000);
