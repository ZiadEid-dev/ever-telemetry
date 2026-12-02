# EVER — Vehicle Control & Telemetry Firmware

Firmware for the **EVER (Electric Vehicle Rally)** car's core control and telemetry system, running on an **STM32F401 "Black Pill"**.

- **Driver display**: battery percentage, remaining range (km), speed and battery temperature on a 20×4 LCD
- **5-second performance boost** on a steering-wheel button, with battery protection
- **Onboard data logging**: every metric, 5 times per second, to CSV files on a microSD card
- **Live telemetry** over USB for monitoring in the pits
- **Unit-tested core logic**: battery, range, speed and boost code runs and is tested on a PC

## Driver display

```
┌────────────────────┐
│ 45 km/h BOOST 3.4s │  speed · boost countdown / cooldown / READY
│BAT  78% ████████░░ │  battery % with bar graph
│RNG  12.4km  T  31C │  remaining range · battery temperature
│52.1V  -18A  LOG003 │  pack voltage · current · log file number
└────────────────────┘
```

The bottom line switches to warnings when needed: a flashing `!! BATT HOT 58C !!`, `BOOST: LOW BATT`, or `NO SD`.

## How it works

| Function | Method |
|---|---|
| **Speed** | Hall sensor on the wheel; the time between pulses gives speed, and the pulse count gives distance |
| **Battery %** | Coulomb counting (integrating the current). LiFePO4 voltage is too flat to trust while driving, so SOC is corrected from the resting voltage only after the pack has rested for 60 s |
| **Remaining range** | Energy left (Wh) ÷ learned consumption (Wh/km, a moving average updated every 100 m) |
| **Battery temperature** | 10k NTC thermistor on the pack, Beta equation |
| **Boost** | Button press → boost output high for exactly 5 s → 30 s cooldown. Refused below 20 % battery or above 55 °C, and cut immediately if the pack overheats mid-boost |
| **Data log** | New `RUN_000.CSV`, `RUN_001.CSV`… for each run; synced to the card every second so a power cut loses at most 1 s |

The main loop is a non-blocking scheduler: sensors at 50 Hz, display at 4 Hz, logging at 5 Hz, USB telemetry at 2 Hz.

## Hardware & wiring

| Signal | Black Pill pin | Notes |
|---|---|---|
| Pack voltage | PA0 | 200 kΩ / 10 kΩ divider (58.4 V → 2.78 V), 100 nF to GND |
| Pack current | PA1 | ACS758LCB-050B, output through a 10 kΩ / 20 kΩ divider |
| Battery temperature | PA2 | 10 kΩ pull-up to 3.3 V, 10 kΩ NTC (B3950) to GND |
| Wheel speed | PB0 | Hall sensor (open collector), internal pull-up |
| Boost button | PB12 | To GND, internal pull-up |
| Boost output | PB13 | To the motor controller's boost/speed input via an optocoupler |
| LCD SDA / SCL | PB7 / PB6 | 20×4 LCD with I2C backpack (address 0x27) |
| SD card | PA4 (CS), PA5, PA6, PA7 | SPI1 |
| Status LED | PC13 | On-board; flashes during boost |

> ⚠️ The analog pins take **3.3 V maximum**. Check the divider outputs with a multimeter before connecting the pack.

All pins and calibration values are in [`include/config.h`](include/config.h). Set the **pack capacity**, **wheel circumference** and **current-sensor zero** for your car.

## Build & upload

Uses [PlatformIO](https://platformio.org) and an ST-Link programmer.

```bash
pio run -e blackpill_f401cc -t upload    # build and flash
pio device monitor                       # live telemetry over USB (115200 baud)
pio test -e native                       # run the unit tests on your PC
```

## Data log format

```
time_s,speed_kmh,distance_km,pack_v,current_a,power_w,soc_pct,energy_used_wh,wh_per_km,range_km,batt_temp_c,boost
12.35,42.3,3.142,52.30,18.6,973,78.3,120.0,28.4,31.2,33.1,1
```

Analyse a run (summary plus speed, power, battery and temperature charts, with the boosts highlighted):

```bash
pip install matplotlib
python3 tools/analyze_run.py RUN_003.CSV
```

## Project structure

```
include/config.h          pins, calibration, vehicle constants
src/main.cpp              scheduler: sensors -> estimation -> boost -> display / log / USB
src/sensors.cpp           ADC sampling, wheel-pulse interrupt
src/dashboard.cpp         20x4 LCD layout, battery bar, warnings
src/logger.cpp            microSD CSV logging (SdFat)
lib/ever_core/            hardware-independent logic (unit-tested on PC)
  battery.cpp             LiFePO4 SOC: coulomb counting + rest-voltage correction
  vehicle.cpp             speed, range estimator, NTC, boost state machine
  telemetry.cpp           CSV record format
test/test_core/           12 unit tests (Unity)
tools/analyze_run.py      log analysis and charts
```

## License

[MIT](LICENSE) © 2026 Ziad Eid
