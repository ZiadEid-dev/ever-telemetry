#include "sensors.h"

#include "config.h"
#include "vehicle.h"

namespace {
const uint16_t ADC_MAX = 4095;
const float ADC_VREF = 3.3f;

volatile uint32_t gLastPulseUs = 0;
volatile uint32_t gPeriodUs = 0;
volatile uint32_t gPulses = 0;

void onWheelPulse() {
  const uint32_t now = micros();
  const uint32_t dt = now - gLastPulseUs;
  if (gLastPulseUs != 0 && dt < WHEEL_DEBOUNCE_US) return;  // contact bounce / noise
  if (gLastPulseUs != 0) gPeriodUs = dt;
  gLastPulseUs = now;
  gPulses++;
}

// Average 16 conversions to reduce noise from the motor controller.
uint16_t readAdc(uint32_t pin) {
  uint32_t sum = 0;
  for (int i = 0; i < 16; i++) sum += analogRead(pin);
  return sum / 16;
}

float adcToVolts(uint16_t raw) { return raw * ADC_VREF / ADC_MAX; }
}  // namespace

void sensorsBegin() {
  analogReadResolution(12);
  pinMode(PIN_WHEEL_SENSOR, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_WHEEL_SENSOR), onWheelPulse, FALLING);
}

SensorReadings sensorsRead() {
  SensorReadings r;
  r.packVolts = adcToVolts(readAdc(PIN_PACK_VOLTAGE)) * VDIV_RATIO;
  r.currentA = CURRENT_SIGN * (adcToVolts(readAdc(PIN_PACK_CURRENT)) - CURRENT_ZERO_V) / CURRENT_V_PER_A;
  r.battTempC = ever::ntcCelsius(readAdc(PIN_BATT_TEMP), ADC_MAX + 1, NTC_PULLUP_OHM, NTC_R25_OHM, NTC_BETA);

  noInterrupts();
  const uint32_t last = gLastPulseUs, period = gPeriodUs, pulses = gPulses;
  interrupts();

  const bool stopped = last == 0 || (micros() - last) > WHEEL_STOP_TIMEOUT_US;
  r.speedKmh = stopped ? 0 : ever::speedKmhFromPeriod(period, MAGNETS_PER_REV, WHEEL_CIRCUMFERENCE_M);
  r.distanceKm = pulses * (WHEEL_CIRCUMFERENCE_M / MAGNETS_PER_REV) / 1000.0f;
  return r;
}
