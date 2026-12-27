#ifndef _DEVICE_h
#define _DEVICE_h

#include <IntegerGlassScreenDrivers.h>
#include <IntegerGlassPlatformPresets.h>

namespace Device
{
	namespace Pins
	{
		// Set to the board pin connected to the DS18B20 data line.
		static constexpr uint8_t TemperatureData = 27;
		// Set to the PWM-capable pin connected to the backlight driver, or UINT8_MAX to disable.
		static constexpr uint8_t Backlight = 26;
	}

	static constexpr bool BacklightActiveHigh = true;
	static constexpr uint32_t SerialBaudRate = 115200;
#if defined(ARDUINO_ARCH_AVR)
	static constexpr uint32_t DisplayI2cClockHz = F_CPU >= 16000000L ? 800000L : 400000L;
#endif
}

#endif
