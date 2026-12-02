// EVER - Electric Vehicle Rally
// Vehicle control & telemetry firmware for the STM32F401 "Black Pill".
//
//  - reads pack voltage, current, battery temperature and wheel speed (50 Hz)
//  - estimates battery %, energy use and remaining range
//  - drives the 20x4 driver display (4 Hz)
//  - 5-second performance boost on a steering-wheel button, with safety limits
//  - logs every metric to a CSV file on the microSD card (5 Hz)
//  - streams the same data over USB for live monitoring in the pits

#include <Arduino.h>

#include "battery.h"
#include "config.h"
#include "dashboard.h"
#include "logger.h"
#include "sensors.h"
#include "telemetry.h"
#include "vehicle.h"

using namespace ever;

BatteryEstimator battery({PACK_CELLS_SERIES, PACK_CAPACITY_AH, 1.0f, 60000});
RangeEstimator range(INITIAL_WH_PER_KM);
BoostController boost({BOOST_DURATION_MS, BOOST_COOLDOWN_MS, BOOST_MIN_SOC, BATT_MAX_TEMP_C});

SensorReadings sensors;
TelemetryRecord record;

uint32_t tSensor = 0, tDisplay = 0, tLog = 0, tFlush = 0, tSerial = 0;
float lastDistanceKm = 0, lastEnergyWh = 0;

// Debounced boost button: returns true once per press.
bool boostPressed(uint32_t now) {
  static bool stable = HIGH, lastRaw = HIGH;
  static uint32_t changedAt = 0;
  const bool raw = digitalRead(PIN_BOOST_BUTTON);
  if (raw != lastRaw) { lastRaw = raw; changedAt = now; }
  if (now - changedAt > 30 && raw != stable) {
    stable = raw;
    return stable == LOW;  // pressed (button pulls to GND)
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BOOST_BUTTON, INPUT_PULLUP);
  pinMode(PIN_BOOST_OUTPUT, OUTPUT);
  digitalWrite(PIN_BOOST_OUTPUT, LOW);
  pinMode(PIN_STATUS_LED, OUTPUT);
  digitalWrite(PIN_STATUS_LED, HIGH);  // off (active low)

  dashboardBegin();
  dashboardSplash();
  sensorsBegin();
  delay(300);                          // let the analog inputs settle

  sensors = sensorsRead();
  battery.begin(sensors.packVolts);    // initial SOC from resting voltage
  if (!loggerBegin()) dashboardMessage("SD CARD NOT FOUND", 3000);
  delay(1200);
  Serial.print(csvHeader());
}

void loop() {
  const uint32_t now = millis();

  // 1. Sensors + estimation (50 Hz)
  if (now - tSensor >= SENSOR_PERIOD_MS) {
    const uint32_t dt = tSensor ? now - tSensor : SENSOR_PERIOD_MS;
    tSensor = now;
    sensors = sensorsRead();
    battery.update(sensors.packVolts, sensors.currentA, dt);

    const float dKm = sensors.distanceKm - lastDistanceKm;
    const float dWh = battery.energyUsedWh() - lastEnergyWh;
    range.update(dWh, dKm);
    lastDistanceKm = sensors.distanceKm;
    lastEnergyWh = battery.energyUsedWh();
  }

  // 2. Boost: button -> 5 s boost output, with SOC / temperature protection
  if (boostPressed(now)) {
    const BoostDenied why = boost.request(now, battery.socPercent(), sensors.battTempC);
    if (why != BoostDenied::None) dashboardMessage(boostDeniedText(why));
  }
  boost.update(now, sensors.battTempC);
  digitalWrite(PIN_BOOST_OUTPUT, boost.active() ? HIGH : LOW);
  digitalWrite(PIN_STATUS_LED, boost.active() && (now / 100) % 2 ? LOW : HIGH);  // flash while boosting

  // 3. Telemetry record shared by display, SD log and USB
  record = {now,
            sensors.speedKmh,
            sensors.distanceKm,
            sensors.packVolts,
            sensors.currentA,
            battery.powerW(),
            battery.socPercent(),
            battery.energyUsedWh(),
            range.whPerKm(),
            range.remainingKm(battery.remainingWh()),
            sensors.battTempC,
            boost.active()};

  // 4. Driver display (4 Hz)
  if (now - tDisplay >= DISPLAY_PERIOD_MS) {
    tDisplay = now;
    dashboardShow({record.speedKmh, record.socPercent, record.rangeKm, record.battTempC,
                   record.packVolts, record.currentA, boost.state(), boost.remainingMs(now),
                   loggerFileNumber()});
  }

  // 5. Data logging (5 Hz, flushed every second)
  if (now - tLog >= LOG_PERIOD_MS) {
    tLog = now;
    loggerWrite(record);
  }
  if (now - tFlush >= LOG_FLUSH_MS) {
    tFlush = now;
    loggerFlush();
    loggerRetry(now);
  }

  // 6. Live telemetry over USB (2 Hz)
  if (now - tSerial >= SERIAL_PERIOD_MS) {
    tSerial = now;
    char line[128];
    formatCsv(line, sizeof(line), record);
    Serial.print(line);
  }
}
