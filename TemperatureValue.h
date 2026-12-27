#ifndef _TEMPERATURE_VALUE_h
#define _TEMPERATURE_VALUE_h

#include <stdint.h>
#include <stdio.h>

namespace Temperature
{
	static constexpr int16_t CentiDegreesPerDegree = 100;
	static constexpr uint8_t TextCapacity = 8;

	// DS18B20 values are in sixteenths of a degree; round half away from zero.
	inline int16_t FromSixteenths(const int16_t raw)
	{
		const int32_t scaled = static_cast<int32_t>(raw) * CentiDegreesPerDegree;
		return static_cast<int16_t>(scaled >= 0 ? (scaled + 8) / 16 : -((-scaled + 8) / 16));
	}

	inline void Format(const int16_t centiDegrees, char (&text)[TextCapacity])
	{
		const int32_t value = centiDegrees;
		const uint16_t magnitude = static_cast<uint16_t>(value < 0 ? -value : value);
		const uint16_t deciDegrees = static_cast<uint16_t>((magnitude + 5U) / 10U);
		snprintf(text, sizeof(text), "%s%u.%u", value < 0 && deciDegrees != 0 ? "-" : "",
			static_cast<unsigned int>(deciDegrees / 10U),
			static_cast<unsigned int>(deciDegrees % 10U));
	}
}

#endif
