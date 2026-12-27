#ifndef _MOCK_TEMPERATURE_TASK_h
#define _MOCK_TEMPERATURE_TASK_h

#include <TScheduler.hpp>
#include "../ProjectConstants.h"

class MockTemperatureTask : public TS::Task
{
private:
	using PublishCallback = bool (*)(int16_t);
	const uint16_t CycleSamples;
	PublishCallback Publish;
	uint16_t Step = 0;

	static int16_t Wave(const uint8_t phase, const int16_t amplitude)
	{
		const int16_t position = phase & 63;
		// Parabolic half-waves approximate a sine without a lookup table.
		const int16_t value = static_cast<int16_t>(static_cast<int32_t>(position) * (64 - position) * amplitude / 1024);
		return (phase & 64) == 0 ? value : -value;
	}

public:
	MockTemperatureTask(TS::Scheduler& scheduler, const uint16_t cycleSamples, PublishCallback publish)
		: TS::Task(ProjectConstants::MockTemperatureSamplingPeriod, TASK_FOREVER, &scheduler, false),
		CycleSamples(cycleSamples), Publish(publish) {}

	bool Callback() override
	{
		const uint8_t phase = static_cast<uint8_t>(static_cast<uint32_t>(Step) * 128 / CycleSamples);
		const int16_t value = static_cast<int16_t>(Wave(phase, 3500) + Wave(static_cast<uint8_t>(phase * 3), 500));
		if (!Publish(value))
			return false;
		Step = static_cast<uint16_t>((Step + 1) % CycleSamples);
		return true;
	}
};

#endif
