#include "vehicle.h"

#include <math.h>

namespace ever {

float speedKmhFromPeriod(uint32_t periodUs, uint8_t magnetsPerRev, float wheelCircM) {
  if (periodUs == 0 || magnetsPerRev == 0) return 0;
  const float metresPerPulse = wheelCircM / magnetsPerRev;
  const float mps = metresPerPulse / (periodUs / 1e6f);
  return mps * 3.6f;
}

void RangeEstimator::update(float deltaWh, float deltaKm) {
  accWh_ += deltaWh;
  accKm_ += deltaKm;
  // Learn consumption every 100 m so stops and short spikes don't dominate.
  if (accKm_ >= 0.1f) {
    const float sample = accWh_ / accKm_;
    if (sample > 0) whPerKm_ += 0.2f * (sample - whPerKm_);  // moving average
    accWh_ = accKm_ = 0;
  }
}

float RangeEstimator::remainingKm(float remainingWh) const {
  if (whPerKm_ <= 0.1f) return 0;
  const float km = remainingWh / whPerKm_;
  return km > 0 ? km : 0;
}

float ntcCelsius(uint16_t adc, uint16_t adcMax, float pullupOhm, float r25Ohm, float beta) {
  if (adc == 0 || adc >= adcMax) return -273.0f;  // shorted / open sensor
  const float r = pullupOhm * adc / (float)(adcMax - adc);
  const float invT = 1.0f / 298.15f + logf(r / r25Ohm) / beta;
  return 1.0f / invT - 273.15f;
}

BoostDenied BoostController::request(uint32_t now, float soc, float tempC) {
  update(now, tempC);
  if (state_ != BoostState::Ready) return BoostDenied::NotReady;
  if (soc < cfg_.minSocPercent) return BoostDenied::LowBattery;
  if (tempC > cfg_.maxBattTempC) return BoostDenied::BatteryHot;
  state_ = BoostState::Active;
  until_ = now + cfg_.durationMs;
  count_++;
  return BoostDenied::None;
}

void BoostController::update(uint32_t now, float tempC) {
  // (int32_t) difference keeps this correct when millis() wraps after 49 days
  if (state_ == BoostState::Active && (tempC > cfg_.maxBattTempC || (int32_t)(now - until_) >= 0)) {
    state_ = BoostState::Cooldown;
    until_ = now + cfg_.cooldownMs;
  } else if (state_ == BoostState::Cooldown && (int32_t)(now - until_) >= 0) {
    state_ = BoostState::Ready;
  }
}

uint32_t BoostController::remainingMs(uint32_t now) const {
  if (state_ == BoostState::Ready) return 0;
  const int32_t left = (int32_t)(until_ - now);
  return left > 0 ? (uint32_t)left : 0;
}

const char* boostDeniedText(BoostDenied d) {
  switch (d) {
    case BoostDenied::NotReady: return "BOOST NOT READY";
    case BoostDenied::LowBattery: return "BOOST: LOW BATT";
    case BoostDenied::BatteryHot: return "BOOST: BATT HOT";
    default: return "";
  }
}

}  // namespace ever
