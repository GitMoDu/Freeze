#ifndef _DEVICE_h
#define _DEVICE_h

#include <Arduino.h>
#include <InertiaModel.h>
#include <Drivers/HardwareInterface/OneWire/BitBangDriver.h>
#include <Drivers/Temperature/DS18B20/Driver.h>

#define FREEZE_BOARD_STM32F1 2
#define FREEZE_BOARD_XIAO_ESP32C3 3
#ifndef FREEZE_BOARD
#if defined(ARDUINO_ARCH_STM32F1)
#define FREEZE_BOARD FREEZE_BOARD_STM32F1
#else
#define FREEZE_BOARD FREEZE_BOARD_XIAO_ESP32C3
#endif
#endif

#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
#if !defined(ARDUINO_XIAO_ESP32C3)
#error "Select the XIAO_ESP32C3 board or explicitly select the matching FREEZE_BOARD."
#endif
#include "Esp32OneWireBus.h"
#elif FREEZE_BOARD == FREEZE_BOARD_STM32F1
#if !defined(ARDUINO_ARCH_STM32F1)
#error "Select an STM32F1 board for FREEZE_BOARD_STM32F1."
#endif
#else
#error "Unknown FREEZE_BOARD selection."
#endif

namespace Device
{
	namespace Pins
	{
#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
		static constexpr uint8_t TemperatureData = 21;

		static constexpr uint8_t Backlight = UINT8_MAX;
		static constexpr uint8_t DisplaySda = 6;
		static constexpr uint8_t DisplayScl = 7;

		static constexpr uint8_t BatteryVoltage = 2;
#else
		static constexpr uint8_t TemperatureData = 27;

		static constexpr uint8_t Backlight = UINT8_MAX;
		static constexpr uint8_t DisplaySda = PB7;
		static constexpr uint8_t DisplayScl = PB6;
#endif
	}

#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
	namespace Battery
	{
		static constexpr uint32_t DividerUpperOhms = 200000;
		static constexpr uint32_t DividerLowerOhms = 200000;
	}
#endif

	namespace Temperature
	{
#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
		using Bus = Esp32OneWireBus<Pins::TemperatureData>;
#else
		using Bus = Inertia::Drivers::HardwareInterface::OneWire::BitBangDriver<Pins::TemperatureData>;
#endif
		using Transport = Inertia::Components::HardwareInterface::OneWire::SynchronousAdapter<Bus>;
		using Sensor = Inertia::Drivers::Temperature::Ds18b20::Driver<Transport>;
	}

	static constexpr bool BacklightActiveHigh = true;
	static constexpr uint32_t SerialBaudRate = 115200;
#if defined(ARDUINO_ARCH_AVR)
	static constexpr uint32_t DisplayI2cClockHz = F_CPU >= 16000000L ? 800000L : 400000L;
#endif
}

#endif
