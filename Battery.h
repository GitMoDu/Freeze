#ifndef _BATTERY_h
#define _BATTERY_h

#include <stdint.h>

namespace Battery
{
	class Data
	{
	private:
		uint8_t Level = 0;
		uint32_t VoltageMillivolts = 0;
		bool Charging = false;
		bool HasReading = false;
		bool HasVoltageReading = false;

	public:
		void Publish(const uint8_t level, const bool charging)
		{
			Level = level;
			Charging = charging;
			HasReading = true;
			HasVoltageReading = false;
		}

		void PublishVoltage(const uint32_t millivolts, const uint8_t level)
		{
			Publish(level, false);
			VoltageMillivolts = millivolts;
			HasVoltageReading = true;
		}

		void SetUnavailable() { HasReading = false; HasVoltageReading = false; }

		bool HasBattery() const { return HasReading; }
		bool HasVoltage() const { return HasVoltageReading; }
		uint32_t GetVoltageMillivolts() const { return VoltageMillivolts; }
		uint8_t GetLevel() const { return Level; }
		bool IsCharging() const { return Charging; }
	};
}

#endif
