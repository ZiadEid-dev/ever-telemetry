#pragma once
// EVER vehicle configuration: pins, sensor calibration and vehicle constants.
//
// ============================================================================
//  FILL IN THE "SET ME" VALUES BEFORE BUILDING.
//  They depend on your car, battery and sensors, so the firmware ships without
//  them on purpose. The build stops with a message naming every value that is
//  still missing. See "Configuration" in README.md for how to measure each one.
// ============================================================================

#include <Arduino.h>

/* ---------------- Pins (STM32F401CC "Black Pill") ----------------
   Default wiring; change if your harness is different. */
#define PIN_PACK_VOLTAGE  PA0   // battery pack voltage via divider   (0-3.3 V!)
#define PIN_PACK_CURRENT  PA1   // current sensor output via divider  (0-3.3 V!)
#define PIN_BATT_TEMP     PA2   // NTC thermistor on the battery pack
#define PIN_WHEEL_SENSOR  PB0   // hall sensor on the wheel
#define PIN_BOOST_BUTTON  PB12  // boost button to GND
#define PIN_BOOST_OUTPUT  PB13  // to motor controller boost input (via optocoupler)
#define PIN_STATUS_LED    PC13  // on-board LED (active LOW)
#define PIN_I2C_SDA       PB7   // 20x4 LCD
#define PIN_I2C_SCL       PB6
#define PIN_SD_CS         PA4   // microSD (SPI1: SCK PA5, MISO PA6, MOSI PA7)

/* ======================= SET ME: display ======================= */
constexpr uint8_t  LCD_I2C_ADDRESS   = 0;      // SET ME: usually 0x27 or 0x3F (run an I2C scanner)

/* ======================= SET ME: battery pack ======================= */
constexpr uint8_t  PACK_CELLS_SERIES = 0;      // SET ME: LiFePO4 cells in series (e.g. 16 for "48 V")
constexpr float    PACK_CAPACITY_AH  = 0;      // SET ME: rated pack capacity in Ah

// Pack voltage divider: pack+ -- R1 -- PIN_PACK_VOLTAGE -- R2 -- GND
constexpr float    VDIV_RATIO        = 0;      // SET ME: (R1 + R2) / R2, then fine-tune with a multimeter

// Current sensor (e.g. Hall-effect ACS758), measured after any divider on its output
constexpr float    CURRENT_ZERO_V    = -1;     // SET ME: sensor output voltage at 0 A (car off)
constexpr float    CURRENT_V_PER_A   = 0;      // SET ME: sensitivity in volts per amp at the pin
constexpr float    CURRENT_SIGN      = 0;      // SET ME: +1, or -1 if discharge reads negative

// Battery temperature NTC: 3.3 V -- pull-up -- PIN_BATT_TEMP -- NTC -- GND
constexpr float    NTC_PULLUP_OHM    = 0;      // SET ME: pull-up resistor (ohms)
constexpr float    NTC_R25_OHM       = 0;      // SET ME: NTC resistance at 25 C (from its datasheet)
constexpr float    NTC_BETA          = 0;      // SET ME: NTC Beta value (from its datasheet)

/* ======================= SET ME: wheel / speed ======================= */
constexpr float    WHEEL_CIRCUMFERENCE_M = 0;  // SET ME: roll the wheel one turn and measure (m)
constexpr uint8_t  MAGNETS_PER_REV       = 0;  // SET ME: magnets passing the hall sensor per turn

/* ======================= SET ME: boost & safety limits ======================= */
constexpr uint32_t BOOST_DURATION_MS   = 5000; // 5-second performance boost
constexpr uint32_t BOOST_COOLDOWN_MS   = 0;    // SET ME: wait before the next boost (ms)
constexpr float    BOOST_MIN_SOC       = -1;   // SET ME: refuse boost below this battery % (0-100)
constexpr float    BATT_MAX_TEMP_C     = 0;    // SET ME: battery temperature limit (from the cell datasheet)

/* ======================= SET ME: range ======================= */
constexpr float    INITIAL_WH_PER_KM   = 0;    // SET ME: starting consumption guess (Wh/km); the car learns after

/* ---------------- Fixed firmware behaviour ---------------- */
constexpr uint32_t WHEEL_DEBOUNCE_US     = 1500;    // ignore pulses closer than this
constexpr uint32_t WHEEL_STOP_TIMEOUT_US = 2000000; // no pulse for 2 s -> speed 0
constexpr uint32_t SENSOR_PERIOD_MS      = 20;      // 50 Hz sampling
constexpr uint32_t DISPLAY_PERIOD_MS     = 250;     // 4 Hz dashboard refresh
constexpr uint32_t LOG_PERIOD_MS         = 200;     // 5 Hz data log
constexpr uint32_t LOG_FLUSH_MS          = 1000;    // write to card every second
constexpr uint32_t SERIAL_PERIOD_MS      = 500;     // live telemetry over USB

/* ---------------- Checks: the build stops until every value is set ---------------- */
static_assert(LCD_I2C_ADDRESS != 0,      "config.h: set LCD_I2C_ADDRESS (usually 0x27 or 0x3F)");
static_assert(PACK_CELLS_SERIES > 0,     "config.h: set PACK_CELLS_SERIES (cells in series)");
static_assert(PACK_CAPACITY_AH > 0,      "config.h: set PACK_CAPACITY_AH (battery capacity in Ah)");
static_assert(VDIV_RATIO > 1,            "config.h: set VDIV_RATIO = (R1 + R2) / R2 of the pack voltage divider");
static_assert(CURRENT_ZERO_V >= 0,       "config.h: set CURRENT_ZERO_V (current sensor output at 0 A)");
static_assert(CURRENT_V_PER_A > 0,       "config.h: set CURRENT_V_PER_A (current sensor volts per amp)");
static_assert(CURRENT_SIGN == 1 || CURRENT_SIGN == -1, "config.h: set CURRENT_SIGN to +1 or -1");
static_assert(NTC_PULLUP_OHM > 0,        "config.h: set NTC_PULLUP_OHM (thermistor pull-up resistor)");
static_assert(NTC_R25_OHM > 0,           "config.h: set NTC_R25_OHM (thermistor resistance at 25 C)");
static_assert(NTC_BETA > 0,              "config.h: set NTC_BETA (thermistor Beta value)");
static_assert(WHEEL_CIRCUMFERENCE_M > 0, "config.h: set WHEEL_CIRCUMFERENCE_M (measured wheel roll-out)");
static_assert(MAGNETS_PER_REV > 0,       "config.h: set MAGNETS_PER_REV (magnets per wheel turn)");
static_assert(BOOST_COOLDOWN_MS > 0,     "config.h: set BOOST_COOLDOWN_MS (time between boosts)");
static_assert(BOOST_MIN_SOC >= 0 && BOOST_MIN_SOC <= 100, "config.h: set BOOST_MIN_SOC (0-100 %)");
static_assert(BATT_MAX_TEMP_C > 0,       "config.h: set BATT_MAX_TEMP_C (battery temperature limit)");
static_assert(INITIAL_WH_PER_KM > 0,     "config.h: set INITIAL_WH_PER_KM (starting consumption estimate)");
