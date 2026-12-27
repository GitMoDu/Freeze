![Freeze temperature display](./Media/experiments_screenshot.jpg)

# Freeze

Arduino-compatible in-freezer temperature logger with a compact 128×64 monochrome display.

Freeze reads a DS18B20 sensor, maintains recent temperature history, and shows:

- Current temperature
- Minimum and maximum temperatures
- Temperature history plot
- Battery status

## Hardware

- STM32-compatible or Arduino-compatible MCU
- ST7567 128×64 SPI display
- DS18B20 temperature sensor
- 4.7 kΩ pull-up resistor on the DS18B20 data line

Pin and display configuration is in `Device.h` and `DisplayConfiguration.h`.

## Dependencies

The current Maple Mini build uses:

- [TaskScheduler](https://github.com/arkhipenko/TaskScheduler) 4.1.2 for cooperative scheduling.
- [IntegerSignal](https://github.com/GitMoDu/IntegerSignal) 1.1.0, used by IntegerGlass and Inertia.
- [IntegerGlass](https://github.com/GitMoDu/IntegerGlass) 2.1 for the display engine and rendering.
- [Inertia](https://github.com/GitMoDu/Inertia) 0.0.2 for the DS18B20 driver and OneWire transport.

These are the versions used for the current build, not minimum version requirements. An external OneWire library is not needed for the DS18B20.

### Additional Inertia dependencies

Inertia also uses these libraries for components that Freeze does not currently use:

- [MicroPrimitive](https://github.com/GitMoDu/MicroPrimitive) for CompactFieldStream and SmokeSignals. Inertia's Arduino library manifest declares it as a dependency, so a library manager may install it automatically.
- [EmbeddedStorage](https://github.com/GitMoDu/EmbeddedStorage) and its [CRC](https://github.com/RobTillaart/CRC) dependency for supported AVR EEPROM storage.
- [SdFat](https://github.com/greiman/SdFat) for the optional SD card driver.

These additional libraries are not required to compile the current Maple Mini configuration. Other Inertia features and boards may have further platform-specific requirements; see the [Inertia documentation](https://github.com/GitMoDu/Inertia#dependencies).

## Configuration

Set the temperature sensor pin in `Device.h`:

```cpp
static constexpr uint8_t TemperatureData = 27;
```
