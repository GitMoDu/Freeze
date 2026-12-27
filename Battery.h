#ifndef _BATTERY_h
#define _BATTERY_h

#include <stdint.h>

namespace Battery
{
	class Data
	{
	private:
		uint8_t Level = 0;
		bool Charging = false;
		bool HasReading = false;

	public:
		void Publish(const uint8_t level, const bool charging)
		{
			Level = level;
			Charging = charging;
			HasReading = true;
		}

		void SetUnavailable() { HasReading = false; }

		bool HasBattery() const { return HasReading; }
		uint8_t GetLevel() const { return Level; }
		bool IsCharging() const { return Charging; }
	};
}

#endif
