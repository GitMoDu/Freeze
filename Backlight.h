#ifndef _BACKLIGHT_h
#define _BACKLIGHT_h

#include <Arduino.h>
#include "Device.h"
#include "DisplayConfiguration.h"
#include "ProjectConstants.h"

namespace Backlight
{
	inline bool Start()
	{
		if (Device::Pins::Backlight == UINT8_MAX)
		{
			if (DisplayConfig::BACKLIGHT != UINT8_MAX)
			{
				pinMode(DisplayConfig::BACKLIGHT, OUTPUT);
				digitalWrite(DisplayConfig::BACKLIGHT, HIGH);
			}
#if defined(SERIAL_LOG)
			else Serial.println(F("PWM backlight not configured."));
#endif
			return true;
		}
#if defined(ARDUINO_ARCH_STM32F1)
		const uint8_t pin = Device::Pins::Backlight;
		if (pin >= BOARD_NR_GPIO_PINS || PIN_MAP[pin].timer_device == nullptr || PIN_MAP[pin].timer_channel == 0
			|| pin == Device::Pins::TemperatureData || pin == DisplayConfig::CS || pin == DisplayConfig::DC
			|| pin == DisplayConfig::RESET || pin == BOARD_SPI1_MOSI_PIN || pin == BOARD_SPI1_MISO_PIN || pin == BOARD_SPI1_SCK_PIN)
		{
#if defined(SERIAL_LOG)
			Serial.println(F("Backlight PWM pin invalid or in use."));
#endif
			return false;
		}
		const uint8_t duty = ProjectConstants::BacklightDutyPercent;
		if (duty == 0 || duty == 100)
		{
			pinMode(pin, OUTPUT);
			digitalWrite(pin, (duty == 100) == Device::BacklightActiveHigh ? HIGH : LOW);
		}
		else
		{
			static_assert(ProjectConstants::BacklightPwmFrequencyHz > 0, "Backlight PWM frequency must be positive.");
			constexpr uint32_t frequency = ProjectConstants::BacklightPwmFrequencyHz;
			constexpr uint32_t ticks = frequency > 0 ? (F_CPU / frequency + ((F_CPU % frequency) >= (frequency / 2 + frequency % 2))) : 0;
			static_assert(ticks >= 100 && ticks <= 65536, "Backlight PWM frequency is outside the supported range.");
			const uint32_t activeTicks = (ticks * duty + 50u) / 100u;
			const uint16_t compare = static_cast<uint16_t>(Device::BacklightActiveHigh ? activeTicks : ticks - activeTicks);
			timer_dev* const timer = PIN_MAP[pin].timer_device;
			timer_pause(timer);
			timer_set_prescaler(timer, 0);
			timer_set_reload(timer, static_cast<uint16_t>(ticks - 1));
			pinMode(pin, PWM);
			timer_set_compare(timer, PIN_MAP[pin].timer_channel, compare);
			timer_generate_update(timer);
			timer_resume(timer);
		}
		return true;
#else
#if defined(SERIAL_LOG)
		Serial.println(F("Backlight PWM is unsupported on this platform."));
#endif
		return false;
#endif
	}
}

#endif
