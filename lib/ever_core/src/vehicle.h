#pragma once
// Speed, range, temperature and the 5-second boost: hardware-independent logic.

#include <stdint.h>

namespace ever {

/* ---------------- Speed ---------------- */

/**
 * Speed from the time between two wheel-sensor pulses.
 * @param pulsePeriodUs   microseconds between pulses (0 = no pulse yet)
 * @param magnetsPerRev   magnets on the wheel
 * @param wheelCircM      wheel circumference in metres
 */
float speedKmhFromPeriod(uint32_t pulsePeriodUs, uint8_t magnetsPerRev, float wheelCircM);

/* ---------------- Range ---------------- */

/** Remaining range from energy left and a learned consumption (Wh/km). */
class RangeEstimator {
 public:
  explicit RangeEstimator(float initialWhPerKm) : whPerKm_(initialWhPerKm) {}

  /** Add energy used (Wh) and distance driven (km) since the last call. */
  void update(float deltaWh, float deltaKm);

  float whPerKm() const { return whPerKm_; }
  float remainingKm(float remainingWh) const;

 private:
  float whPerKm_;
  float accWh_ = 0, accKm_ = 0;
};

/* ---------------- Temperature ---------------- */

/**
 * NTC thermistor (Beta model) wired as: 3.3 V -- R_pullup -- ADC -- NTC -- GND.
 * Returns degrees Celsius, or -273 if the sensor is disconnected/shorted.
 */
float ntcCelsius(uint16_t adc, uint16_t adcMax, float pullupOhm, float r25Ohm, float beta);

/* ---------------- Boost ---------------- */

enum class BoostState : uint8_t { Ready, Active, Cooldown };
enum class BoostDenied : uint8_t { None, NotReady, LowBattery, BatteryHot };

struct BoostConfig {
  uint32_t durationMs;   // 5000: boost lasts 5 seconds
  uint32_t cooldownMs;   // rest time before the next boost
  float minSocPercent;   // refuse boost below this charge
  float maxBattTempC;    // refuse boost above this temperature
};

class BoostController {
 public:
  explicit BoostController(const BoostConfig& cfg) : cfg_(cfg) {}

  /** Driver pressed the boost button. Returns why it was refused, or None. */
  BoostDenied request(uint32_t nowMs, float socPercent, float battTempC);

  /** Advance timers. Ends the boost early if the battery overheats. */
  void update(uint32_t nowMs, float battTempC);

  bool active() const { return state_ == BoostState::Active; }
  BoostState state() const { return state_; }
  /** Milliseconds left in the current boost or cooldown (0 when ready). */
  uint32_t remainingMs(uint32_t nowMs) const;
  uint16_t count() const { return count_; }

 private:
  BoostConfig cfg_;
  BoostState state_ = BoostState::Ready;
  uint32_t until_ = 0;
  uint16_t count_ = 0;
};

const char* boostDeniedText(BoostDenied d);

}  // namespace ever
