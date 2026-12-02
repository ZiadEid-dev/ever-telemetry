#include "telemetry.h"

#include <stdio.h>

namespace ever {

const char* csvHeader() {
  return "time_s,speed_kmh,distance_km,pack_v,current_a,power_w,soc_pct,"
         "energy_used_wh,wh_per_km,range_km,batt_temp_c,boost\n";
}

namespace {
// Fixed-point formatting: newlib-nano on the STM32 has no %f in printf by default.
int putFixed(char* out, size_t size, float v, int decimals) {
  long scale = 1;
  for (int i = 0; i < decimals; i++) scale *= 10;
  const bool neg = v < 0;
  long x = (long)((neg ? -v : v) * scale + 0.5f);
  if (decimals == 0) return snprintf(out, size, "%s%ld", neg && x ? "-" : "", x);
  return snprintf(out, size, "%s%ld.%0*ld", neg && x ? "-" : "", x / scale, decimals, x % scale);
}
}  // namespace

int formatCsv(char* out, size_t size, const TelemetryRecord& r) {
  struct Field { float v; int dec; };
  const Field fields[] = {
      {r.timeMs / 1000.0f, 2}, {r.speedKmh, 1}, {r.distanceKm, 3}, {r.packVolts, 2},
      {r.currentA, 1}, {r.powerW, 0}, {r.socPercent, 1}, {r.energyUsedWh, 1},
      {r.whPerKm, 1}, {r.rangeKm, 1}, {r.battTempC, 1},
  };
  if (size == 0) return 0;
  // snprintf returns the length it *wanted* to write, so stop as soon as the buffer is full.
  auto truncated = [&](size_t n) { return n >= size; };
  size_t n = 0;
  for (const Field& f : fields) {
    n += putFixed(out + n, size - n, f.v, f.dec);
    if (truncated(n + 1)) { out[size - 1] = '\0'; return (int)size - 1; }
    out[n++] = ',';
  }
  n += snprintf(out + n, size - n, "%d\n", r.boost ? 1 : 0);
  if (truncated(n)) { out[size - 1] = '\0'; return (int)size - 1; }
  return (int)n;
}

}  // namespace ever
