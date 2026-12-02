#pragma once
// One row of the onboard data log, and its CSV format.

#include <stddef.h>
#include <stdint.h>

namespace ever {

struct TelemetryRecord {
  uint32_t timeMs;
  float speedKmh;
  float distanceKm;
  float packVolts;
  float currentA;
  float powerW;
  float socPercent;
  float energyUsedWh;
  float whPerKm;
  float rangeKm;
  float battTempC;
  bool boost;
};

/** Column names, matching formatCsv(). */
const char* csvHeader();

/** Writes one CSV line (with trailing newline). Returns characters written. */
int formatCsv(char* out, size_t size, const TelemetryRecord& r);

}  // namespace ever
