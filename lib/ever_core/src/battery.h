#pragma once
// Battery state-of-charge (SOC) estimation for a LiFePO4 pack.
//
// LiFePO4 has a very flat voltage curve, so voltage alone gives a poor SOC
// while driving. We use coulomb counting (integrating current over time) and
// only trust the voltage when the pack has been resting for a while.

#include <stdint.h>

namespace ever {

/** Open-circuit voltage of one LiFePO4 cell -> state of charge (0-100 %). */
float lifepo4SocFromCellVoltage(float cellVolts);

struct BatteryConfig {
  uint8_t cellsInSeries;      // 16 for a 48 V (51.2 V nominal) pack
  float capacityAh;           // rated capacity
  float restCurrentA;         // below this the pack counts as "resting"
  uint32_t restTimeMs;        // rest this long before trusting voltage
};

class BatteryEstimator {
 public:
  explicit BatteryEstimator(const BatteryConfig& cfg);

  /** Start from the resting pack voltage (call once at power-up). */
  void begin(float packVolts);

  /**
   * Update with a new measurement.
   * @param packVolts  pack voltage (V)
   * @param currentA   discharge current, positive = leaving the battery (A)
   * @param dtMs       time since the previous update (ms)
   */
  void update(float packVolts, float currentA, uint32_t dtMs);

  float socPercent() const { return soc_; }
  float remainingWh() const;           // usable energy left
  float energyUsedWh() const { return usedWh_; }
  float powerW() const { return powerW_; }

 private:
  BatteryConfig cfg_;
  float soc_ = 0;
  float usedWh_ = 0;
  float powerW_ = 0;
  float nominalVolts_;
  uint32_t restMs_ = 0;
};

}  // namespace ever
