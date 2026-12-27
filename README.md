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

## Configuration

Set the temperature sensor pin in `Device.h`:

```cpp
static constexpr uint8_t TemperatureData = 27;
