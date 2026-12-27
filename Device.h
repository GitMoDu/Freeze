#ifndef _DEVICE_h
#define _DEVICE_h

#include <IntegerGlassScreenDrivers.h>
#include <IntegerGlassPlatformPresets.h>
#if defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_STM32F1) || defined(ARDUINO_ARCH_STM32)
#include <InertiaDrivers.h>
#endif

namespace Device
{
	namespace Pins
	{
		// Set to the board pin connected to the DS18B20 data line.
		static constexpr uint8_t TemperatureData = 27;
		// Set to the PWM-capable pin connected to the backlight driver, or UINT8_MAX to disable.
		static constexpr uint8_t Backlight = 26;
	}

#if defined(ARDUINO_ARCH_AVR) || defined(ARDUINO_ARCH_STM32F1) || defined(ARDUINO_ARCH_STM32)
	namespace Temperature
	{
		using Bus = Inertia::Drivers::HardwareInterface::OneWire::BitBangDriver<Pins::TemperatureData>;
		using Transport = Inertia::Components::HardwareInterface::OneWire::SynchronousAdapter<Bus>;
		using Sensor = Inertia::Drivers::Temperature::Ds18b20::Driver<Transport>;
	}
#endif

	static constexpr bool BacklightActiveHigh = true;
	static constexpr uint32_t SerialBaudRate = 115200;
#if defined(ARDUINO_ARCH_AVR)
	static constexpr uint32_t DisplayI2cClockHz = F_CPU >= 16000000L ? 800000L : 400000L;
#endif
}

#endif
