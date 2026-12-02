#include "logger.h"

#include <SdFat.h>

#include "config.h"

namespace {
SdFs sd;
FsFile file;
int gFileNumber = -1;
uint32_t gLastRetry = 0;
}  // namespace

bool loggerBegin() {
  gFileNumber = -1;
  if (!sd.begin(SdSpiConfig(PIN_SD_CS, DEDICATED_SPI, SD_SCK_MHZ(18)))) return false;

  char name[16];
  for (int i = 0; i < 1000; i++) {
    snprintf(name, sizeof(name), "RUN_%03d.CSV", i);
    if (!sd.exists(name)) {
      if (!file.open(name, O_WRONLY | O_CREAT | O_EXCL)) return false;
      file.print(ever::csvHeader());
      file.sync();
      gFileNumber = i;
      return true;
    }
  }
  return false;  // card full of runs
}

void loggerWrite(const ever::TelemetryRecord& r) {
  if (gFileNumber < 0) return;
  char line[128];
  const int n = ever::formatCsv(line, sizeof(line), r);
  if (file.write(line, n) != (size_t)n) {
    file.close();       // card removed or full: stop and show "NO SD"
    gFileNumber = -1;
  }
}

void loggerFlush() {
  if (gFileNumber >= 0) file.sync();   // data is safe even if power is cut
}

int loggerFileNumber() { return gFileNumber; }

void loggerRetry(uint32_t nowMs) {
  if (gFileNumber >= 0 || nowMs - gLastRetry < 5000) return;
  gLastRetry = nowMs;
  loggerBegin();
}
