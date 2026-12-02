#pragma once
// Onboard data logging to a microSD card: one CSV file per run (RUN_000.CSV, RUN_001.CSV ...).

#include "telemetry.h"

bool loggerBegin();                          // mount card and open the next RUN_xxx.CSV
void loggerWrite(const ever::TelemetryRecord& r);
void loggerFlush();                          // push buffered data to the card
int loggerFileNumber();                      // -1 when no card / not logging
void loggerRetry(uint32_t nowMs);            // re-try mounting if the card was missing
