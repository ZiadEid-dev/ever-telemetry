#pragma once
// Raw sensor access: battery voltage/current/temperature and the wheel hall sensor.

#include <Arduino.h>

struct SensorReadings {
  float packVolts;
  float currentA;      // positive = discharging
  float battTempC;     // -273 if the probe is disconnected
  float speedKmh;
  float distanceKm;    // since power-up
};

void sensorsBegin();
SensorReadings sensorsRead();
