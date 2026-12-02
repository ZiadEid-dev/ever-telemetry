#pragma once
// EVER vehicle configuration: pins, sensor calibration and vehicle constants.
// Change the values marked CALIBRATE to match your car.

#include <Arduino.h>

/* ---------------- Pins (STM32F401CC "Black Pill") ---------------- */
// Analog inputs (0-3.3 V max!)
#define PIN_PACK_VOLTAGE  PA0   // battery pack voltage via divider
#define PIN_PACK_CURRENT  PA1   // ACS758 current sensor via divider
#define PIN_BATT_TEMP     PA2   // NTC thermistor on the battery pack

// Digital
#define PIN_WHEEL_SENSOR  PB0   // hall sensor on the wheel (open collector, pulled up)
#define PIN_BOOST_BUTTON  PB12  // steering-wheel boost button to GND
#define PIN_BOOST_OUTPUT  PB13  // to motor controller boost input (via optocoupler)
#define PIN_STATUS_LED    PC13  // on-board LED (active LOW)

// 20x4 I2C LCD (I2C1)
#define PIN_I2C_SDA       PB7
#define PIN_I2C_SCL       PB6
#define LCD_I2C_ADDRESS   0x27  // CALIBRATE: 0x27 or 0x3F depending on the backpack

// microSD card (SPI1: SCK PA5, MISO PA6, MOSI PA7)
#define PIN_SD_CS         PA4

/* ---------------- Battery pack ---------------- */
const uint8_t  PACK_CELLS_SERIES = 16;     // 16S LiFePO4 = 51.2 V nominal ("48 V")
const float    PACK_CAPACITY_AH  = 20.0f;  // CALIBRATE: your pack's rated capacity

// Voltage divider: pack+ -- 200k -- PA0 -- 10k -- GND (58.4 V full -> 2.78 V)
const float    VDIV_RATIO        = (200.0f + 10.0f) / 10.0f;  // CALIBRATE with a multimeter

// ACS758LCB-050B: 40 mV/A, 2.5 V at 0 A, output scaled by a 10k/20k divider (x 0.667)
const float    CURRENT_ZERO_V    = 2.5f * 0.6667f;   // CALIBRATE: read with the car off
const float    CURRENT_V_PER_A   = 0.040f * 0.6667f;
const float    CURRENT_SIGN      = 1.0f;             // set to -1 if discharge reads negative

// NTC: 3.3 V -- 10k -- PA2 -- NTC 10k (B3950) -- GND
const float    NTC_PULLUP_OHM    = 10000.0f;
const float    NTC_R25_OHM       = 10000.0f;
const float    NTC_BETA          = 3950.0f;

/* ---------------- Wheel / speed ---------------- */
const float    WHEEL_CIRCUMFERENCE_M = 1.76f;  // CALIBRATE: measure one wheel roll-out
const uint8_t  MAGNETS_PER_REV       = 1;
const uint32_t WHEEL_DEBOUNCE_US     = 1500;   // ignore pulses closer than this (~4000 km/h)
const uint32_t WHEEL_STOP_TIMEOUT_US = 2000000;// no pulse for 2 s -> speed 0

/* ---------------- Boost ---------------- */
const uint32_t BOOST_DURATION_MS   = 5000;     // 5-second performance boost
const uint32_t BOOST_COOLDOWN_MS   = 30000;    // before it can be used again
const float    BOOST_MIN_SOC       = 20.0f;    // %
const float    BATT_MAX_TEMP_C     = 55.0f;    // boost refused / cut above this

/* ---------------- Range ---------------- */
const float    INITIAL_WH_PER_KM   = 25.0f;    // first guess until the car learns

/* ---------------- Timing ---------------- */
const uint32_t SENSOR_PERIOD_MS    = 20;       // 50 Hz sampling
const uint32_t DISPLAY_PERIOD_MS   = 250;      // 4 Hz dashboard refresh
const uint32_t LOG_PERIOD_MS       = 200;      // 5 Hz data log
const uint32_t LOG_FLUSH_MS        = 1000;     // write to card every second
const uint32_t SERIAL_PERIOD_MS    = 500;      // live telemetry over USB
