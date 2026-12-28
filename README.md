![Freeze temperature display](./Media/experiments_screenshot.jpg)

# Freeze

Arduino-compatible in-freezer temperature logger with a compact 128×64 monochrome display.

Freeze reads a DS18B20 sensor, maintains recent temperature history, and shows:

- Current temperature
- Minimum and maximum temperatures
- Temperature history plot
- Battery status

## Hardware

The default target is the **Seeed Studio XIAO ESP32-C3**; a Maple Mini STM32F1 test configuration is also supported. Both use a 128×64 SH1106 I2C OLED at address 0x3c. The XIAO configuration uses SDA D4/GPIO6 and SCL D5/GPIO7; the Maple Mini uses PB7 (D15)/PB6 (D16). Connect VCC to 3.3 V and GND to ground. I2C requires pull-ups to 3.3 V on SDA and SCL; many display modules already include them. No display backlight or separate reset pin is configured.

Both configurations use an externally powered DS18B20. The XIAO configuration assigns data to D6/GPIO21 and the STM32 to pin 27. Connect VDD to 3.3 V and GND to ground, with a 4.7 kΩ pull-up between data and 3.3 V. Do not use parasite power. The XIAO pin assignments are proposed defaults; verify them against the actual wiring before running the firmware.

The XIAO battery-voltage divider follows [Seeed's tutorial](https://wiki.seeedstudio.com/XIAO_ESP32C3_Getting_Started/#check-the-battery-voltage): battery positive connects through 200 kΩ to the midpoint, which connects to A0/D0 (GPIO2, ADC1_CH2), and another 200 kΩ connects the midpoint to battery negative/ground. The ADC sees half the battery voltage. GPIO2 is also a strapping pin; see the manufacturer's pinout and boot-mode notes.

The XIAO battery task averages 16 calibrated ADC readings every `BatterySamplingPeriod` and applies the divider ratio in `Device.h`. It publishes millivolts and a linear, clamped indicator level using `BatteryEmptyMillivolts` and `BatteryFullMillivolts` in `ProjectConstants.h`. The defaults (3000–4200 mV) are approximate single-cell Li-ion display endpoints, not protection thresholds or an accurate state-of-charge measurement; adjust them for the actual cell. USB charging and load affect voltage, and the divider does not report charging status. An ADC reading of zero or an error is reported as unavailable; verify calibration against a meter. Set `USE_MOCK_BATTERY` to 1 for simulated readings. The STM32 retains simulated readings by default; its real-battery path is unavailable.

## Dependencies

The builds use:

- [TaskScheduler](https://github.com/arkhipenko/TaskScheduler) 4.1.2 for cooperative scheduling.
- [IntegerSignal](https://github.com/GitMoDu/IntegerSignal) 1.1.0, used by IntegerGlass and Inertia.
- [IntegerGlass](https://github.com/GitMoDu/IntegerGlass) 2.1 for the display engine and rendering.
- [Inertia](https://github.com/GitMoDu/Inertia) 0.0.2 for the DS18B20 driver and transport.
- [OneWire](https://github.com/PaulStoffregen/OneWire) for the ESP32 OneWire bus; the STM32 build uses Inertia's built-in bit-banged bus instead.

These are the versions used for the current Maple Mini build, not minimum version requirements.

### Additional Inertia dependencies

Inertia's model header also requires [MicroPrimitive](https://github.com/GitMoDu/MicroPrimitive). On ESP32 it includes [ReefwingAHRS](https://github.com/Reefwing-Software/Reefwing-AHRS) and its Reefwing_imuTypes dependency, even though Freeze does not use AHRS. A library manager may install declared dependencies automatically.

Other Inertia features may require [EmbeddedStorage](https://github.com/GitMoDu/EmbeddedStorage), [CRC](https://github.com/RobTillaart/CRC), or [SdFat](https://github.com/greiman/SdFat); see the [Inertia documentation](https://github.com/GitMoDu/Inertia#dependencies).

## Configuration

Select XIAO_ESP32C3 or Maple Mini in Arduino/Visual Micro. `FREEZE_BOARD` selects STM32F1 automatically for STM32F1 builds and otherwise defaults to `FREEZE_BOARD_XIAO_ESP32C3`. It may also be explicitly defined at compile time; a board mismatch fails the build.

Board pins are configured in `Device.h`; both configurations use the IntegerGlass SH1106 I2C driver selected in `DisplayConfiguration.h`. The STM32 uses hardware I2C1. Both need an IntegerGlass checkout containing `ScreenDriverSH1106_I2C.h` and `SH1106::Panel128x64::ColumnOffsetEnum`, rather than the published 2.1 release. The driver selects `Column2`; for a different module, change it to the appropriate named offset from `Column0` through `Column4`. `USE_MOCK_TEMPERATURE` and `USE_MOCK_BATTERY` can be overridden at compile time for testing.
