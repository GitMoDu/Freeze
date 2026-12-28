#ifndef _BATTERY_TASK_h
#define _BATTERY_TASK_h

#include <TScheduler.hpp>
#include "../Battery.h"
#include "../Device.h"
#include "../ProjectConstants.h"

class BatteryTask : public TS::Task
{
private:
	Battery::Data& BatteryData;
#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
	static constexpr uint8_t SampleCount = 16;
	bool Initialized = false;
#if defined(SERIAL_LOG)
	bool FailureReported = false;
#endif

	static uint8_t LevelFromMillivolts(const uint32_t millivolts)
	{
		if (millivolts <= ProjectConstants::BatteryEmptyMillivolts) return 0;
		if (millivolts >= ProjectConstants::BatteryFullMillivolts) return UINT8_MAX;
		return static_cast<uint8_t>(static_cast<uint64_t>(millivolts - ProjectConstants::BatteryEmptyMillivolts) * UINT8_MAX
			/ (ProjectConstants::BatteryFullMillivolts - ProjectConstants::BatteryEmptyMillivolts));
	}
#endif

public:
	BatteryTask(TS::Scheduler& scheduler, Battery::Data& batteryData)
		: TS::Task(ProjectConstants::BatterySamplingPeriod, TASK_FOREVER, &scheduler, false), BatteryData(batteryData) {}

	bool Callback() override
	{
#if FREEZE_BOARD == FREEZE_BOARD_XIAO_ESP32C3
		static_assert(Device::Battery::DividerLowerOhms > 0, "Battery divider lower resistor must be positive.");
		if (!Initialized)
		{
			pinMode(Device::Pins::BatteryVoltage, INPUT);
			analogSetPinAttenuation(Device::Pins::BatteryVoltage, ADC_11db);
			Initialized = true;
		}

		uint32_t sum = 0;
		for (uint8_t i = 0; i < SampleCount; ++i)
		{
			const int32_t sample = analogReadMilliVolts(Device::Pins::BatteryVoltage);
			if (sample <= 0 || sample > 3300)
			{
				BatteryData.SetUnavailable();
#if defined(SERIAL_LOG)
				if (!FailureReported) Serial.println(F("Battery ADC reading unavailable; check divider and ADC."));
				FailureReported = true;
#endif
				return true;
			}
			sum += static_cast<uint32_t>(sample);
		}
		const uint64_t dividerTotal = static_cast<uint64_t>(Device::Battery::DividerUpperOhms) + Device::Battery::DividerLowerOhms;
		const uint64_t divisor = static_cast<uint64_t>(SampleCount) * Device::Battery::DividerLowerOhms;
		const uint64_t millivolts = (static_cast<uint64_t>(sum) * dividerTotal + divisor / 2) / divisor;
		if (millivolts > UINT32_MAX)
		{
			BatteryData.SetUnavailable();
#if defined(SERIAL_LOG)
			if (!FailureReported) Serial.println(F("Battery voltage exceeds representable range; check divider configuration."));
			FailureReported = true;
#endif
			return true;
		}
		const uint32_t voltage = static_cast<uint32_t>(millivolts);
		BatteryData.PublishVoltage(voltage, LevelFromMillivolts(voltage));
#if defined(SERIAL_LOG)
		FailureReported = false;
		Serial.print(F("Battery: "));
		Serial.print(voltage);
		Serial.println(F(" mV"));
#endif
#else
		BatteryData.SetUnavailable();
#endif
		return true;
	}
};

#endif
