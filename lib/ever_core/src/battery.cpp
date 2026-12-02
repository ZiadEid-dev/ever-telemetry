#include "battery.h"

namespace ever {

namespace {
// Typical LiFePO4 resting (open-circuit) voltage per cell vs. SOC.
struct OcvPoint { float volts; float soc; };
const OcvPoint kOcv[] = {
    {2.50f, 0},  {3.00f, 5},  {3.20f, 10}, {3.25f, 20}, {3.28f, 30},
    {3.30f, 40}, {3.31f, 50}, {3.32f, 60}, {3.33f, 70}, {3.35f, 80},
    {3.38f, 90}, {3.45f, 97}, {3.60f, 100},
};
const int kOcvN = sizeof(kOcv) / sizeof(kOcv[0]);

float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
}  // namespace

float lifepo4SocFromCellVoltage(float v) {
  if (v <= kOcv[0].volts) return 0;
  if (v >= kOcv[kOcvN - 1].volts) return 100;
  for (int i = 1; i < kOcvN; i++) {
    if (v <= kOcv[i].volts) {
      const OcvPoint& a = kOcv[i - 1];
      const OcvPoint& b = kOcv[i];
      return a.soc + (v - a.volts) * (b.soc - a.soc) / (b.volts - a.volts);
    }
  }
  return 100;
}

BatteryEstimator::BatteryEstimator(const BatteryConfig& cfg)
    : cfg_(cfg), nominalVolts_(3.2f * cfg.cellsInSeries) {}

void BatteryEstimator::begin(float packVolts) {
  soc_ = lifepo4SocFromCellVoltage(packVolts / cfg_.cellsInSeries);
  usedWh_ = 0;
  restMs_ = 0;
}

void BatteryEstimator::update(float packVolts, float currentA, uint32_t dtMs) {
  const float hours = dtMs / 3600000.0f;
  powerW_ = packVolts * currentA;
  usedWh_ += powerW_ * hours;

  // Coulomb counting: Ah removed / capacity
  soc_ -= 100.0f * currentA * hours / cfg_.capacityAh;

  // When the pack has rested long enough, slowly pull SOC toward the voltage-based value
  if (currentA < cfg_.restCurrentA && currentA > -cfg_.restCurrentA) {
    restMs_ += dtMs;
    if (restMs_ >= cfg_.restTimeMs) {
      const float ocvSoc = lifepo4SocFromCellVoltage(packVolts / cfg_.cellsInSeries);
      const float k = clampf(dtMs / 30000.0f, 0, 1);  // ~30 s time constant
      soc_ += (ocvSoc - soc_) * k;
    }
  } else {
    restMs_ = 0;
  }
  soc_ = clampf(soc_, 0, 100);
}

float BatteryEstimator::remainingWh() const {
  return soc_ / 100.0f * cfg_.capacityAh * nominalVolts_;
}

}  // namespace ever
