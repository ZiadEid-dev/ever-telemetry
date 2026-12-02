// Unit tests for the vehicle logic. Run on the PC: pio test -e native
#include <string.h>
#include <unity.h>

#include "battery.h"
#include "telemetry.h"
#include "vehicle.h"

using namespace ever;

void setUp() {}
void tearDown() {}

/* ---- battery ---- */
void test_ocv_table_endpoints_and_monotonic() {
  TEST_ASSERT_EQUAL_FLOAT(0, lifepo4SocFromCellVoltage(2.4f));
  TEST_ASSERT_EQUAL_FLOAT(100, lifepo4SocFromCellVoltage(3.7f));
  float prev = -1;
  for (float v = 2.5f; v <= 3.6f; v += 0.005f) {
    float s = lifepo4SocFromCellVoltage(v);
    TEST_ASSERT_TRUE(s >= prev);
    prev = s;
  }
}

void test_coulomb_counting_half_capacity() {
  BatteryEstimator b({16, 20.0f, 1.0f, 60000});
  b.begin(16 * 3.60f);                         // full pack -> 100 %
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 100, b.socPercent());
  for (int i = 0; i < 3600; i++) b.update(51.2f, 10.0f, 1000);  // 10 A for 1 h = 10 Ah
  TEST_ASSERT_FLOAT_WITHIN(0.2f, 50, b.socPercent());           // 10 of 20 Ah used
  TEST_ASSERT_FLOAT_WITHIN(1.0f, 512, b.energyUsedWh());        // 51.2 V * 10 A * 1 h
}

void test_rest_recalibrates_toward_voltage() {
  BatteryEstimator b({16, 20.0f, 1.0f, 60000});
  b.begin(16 * 3.60f);                          // starts at 100 %
  for (int i = 0; i < 300; i++) b.update(16 * 3.30f, 0.0f, 1000);  // resting at 40 % voltage for 5 min
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 40, b.socPercent());
}

void test_no_recalibration_while_driving() {
  BatteryEstimator b({16, 20.0f, 1.0f, 60000});
  b.begin(16 * 3.60f);
  for (int i = 0; i < 300; i++) b.update(16 * 3.10f, 2.0f, 1000);  // sagging voltage under load
  TEST_ASSERT_TRUE(b.socPercent() > 98);       // only 0.17 Ah used, voltage ignored
}

/* ---- speed ---- */
void test_speed_from_pulse_period() {
  // 1 magnet, 1.8 m wheel, one pulse every 0.162 s -> 1.8 / 0.162 = 11.11 m/s = 40 km/h
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 40.0f, speedKmhFromPeriod(162000, 1, 1.8f));
  TEST_ASSERT_FLOAT_WITHIN(0.05f, 40.0f, speedKmhFromPeriod(81000, 2, 1.8f));
  TEST_ASSERT_EQUAL_FLOAT(0, speedKmhFromPeriod(0, 1, 1.8f));
}

/* ---- range ---- */
void test_range_learns_consumption() {
  RangeEstimator r(25.0f);
  for (int i = 0; i < 200; i++) r.update(1.5f, 0.05f);  // 30 Wh/km driving
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 30.0f, r.whPerKm());
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 10.0f, r.remainingKm(300.0f));
  TEST_ASSERT_EQUAL_FLOAT(0, r.remainingKm(-5.0f));
}

/* ---- temperature ---- */
void test_ntc_at_25c_and_hotter() {
  // equal resistors -> mid-scale ADC -> 25 C
  TEST_ASSERT_FLOAT_WITHIN(0.1f, 25.0f, ntcCelsius(2048, 4096, 10000, 10000, 3950));
  // NTC resistance drops when hot -> lower ADC reading -> higher temperature
  TEST_ASSERT_TRUE(ntcCelsius(1000, 4096, 10000, 10000, 3950) > 45.0f);
  TEST_ASSERT_EQUAL_FLOAT(-273.0f, ntcCelsius(0, 4096, 10000, 10000, 3950));
  TEST_ASSERT_EQUAL_FLOAT(-273.0f, ntcCelsius(4096, 4096, 10000, 10000, 3950));
}

/* ---- boost ---- */
const BoostConfig kBoost{5000, 30000, 20.0f, 55.0f};

void test_boost_lasts_five_seconds_then_cools_down() {
  BoostController b(kBoost);
  TEST_ASSERT_EQUAL(BoostDenied::None, b.request(1000, 80, 30));
  TEST_ASSERT_TRUE(b.active());
  b.update(5999, 30);
  TEST_ASSERT_TRUE(b.active());
  TEST_ASSERT_EQUAL_UINT32(1, b.remainingMs(5999));
  b.update(6000, 30);                                 // exactly 5 s later
  TEST_ASSERT_FALSE(b.active());
  TEST_ASSERT_EQUAL(BoostState::Cooldown, b.state());
  TEST_ASSERT_EQUAL(BoostDenied::NotReady, b.request(10000, 80, 30));
  b.update(36000, 30);
  TEST_ASSERT_EQUAL(BoostState::Ready, b.state());
  TEST_ASSERT_EQUAL(BoostDenied::None, b.request(36000, 80, 30));
  TEST_ASSERT_EQUAL_UINT16(2, b.count());
}

void test_boost_safety_limits() {
  BoostController b(kBoost);
  TEST_ASSERT_EQUAL(BoostDenied::LowBattery, b.request(0, 15, 30));
  TEST_ASSERT_EQUAL(BoostDenied::BatteryHot, b.request(0, 80, 60));
  TEST_ASSERT_EQUAL(BoostDenied::None, b.request(0, 80, 40));
  b.update(1000, 58);                                 // overheats during boost
  TEST_ASSERT_FALSE(b.active());
}

void test_boost_survives_millis_wraparound() {
  BoostController b(kBoost);
  const uint32_t nearWrap = 0xFFFFFFFFu - 2000;
  b.request(nearWrap, 80, 30);
  b.update(nearWrap + 1000, 30);
  TEST_ASSERT_TRUE(b.active());
  b.update(nearWrap + 5000, 30);                      // wrapped past zero
  TEST_ASSERT_FALSE(b.active());
}

/* ---- log format ---- */
void test_csv_line() {
  TelemetryRecord r{12345, 42.26f, 3.1415f, 52.3f, -12.34f, 645.2f, 78.25f, 120.0f, 28.4f, 31.2f, 33.05f, true};
  char buf[160];
  formatCsv(buf, sizeof(buf), r);
  TEST_ASSERT_EQUAL_STRING("12.35,42.3,3.142,52.30,-12.3,645,78.3,120.0,28.4,31.2,33.1,1\n", buf);
  // the header has the same number of columns
  int commasHeader = 0, commasLine = 0;
  for (const char* p = csvHeader(); *p; p++) commasHeader += *p == ',';
  for (const char* p = buf; *p; p++) commasLine += *p == ',';
  TEST_ASSERT_EQUAL_INT(commasHeader, commasLine);
}

void test_csv_never_overflows() {
  TelemetryRecord r{};
  char buf[16];
  memset(buf, 'X', sizeof(buf));
  int n = formatCsv(buf, 10, r);
  TEST_ASSERT_TRUE(n < 10);
  TEST_ASSERT_EQUAL_CHAR('X', buf[10]);   // nothing written past the limit
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_ocv_table_endpoints_and_monotonic);
  RUN_TEST(test_coulomb_counting_half_capacity);
  RUN_TEST(test_rest_recalibrates_toward_voltage);
  RUN_TEST(test_no_recalibration_while_driving);
  RUN_TEST(test_speed_from_pulse_period);
  RUN_TEST(test_range_learns_consumption);
  RUN_TEST(test_ntc_at_25c_and_hotter);
  RUN_TEST(test_boost_lasts_five_seconds_then_cools_down);
  RUN_TEST(test_boost_safety_limits);
  RUN_TEST(test_boost_survives_millis_wraparound);
  RUN_TEST(test_csv_line);
  RUN_TEST(test_csv_never_overflows);
  return UNITY_END();
}
