#ifndef _MOCK_BATTERY_TASK_h
#define _MOCK_BATTERY_TASK_h

#include <TScheduler.hpp>
#include "../ProjectConstants.h"

class MockBatteryTask : public TS::Task
{
private:
	using PublishCallback = void (*)(uint8_t, bool);
	PublishCallback Publish;
	uint8_t Step = 0;

public:
	MockBatteryTask(TS::Scheduler& scheduler, PublishCallback publish)
		: TS::Task(ProjectConstants::BatterySamplingPeriod, TASK_FOREVER, &scheduler, false), Publish(publish) {}

	bool Callback() override
	{
		Publish(static_cast<uint8_t>(static_cast<uint16_t>(Step) * UINT8_MAX / 4), Step < 4);
		Step = static_cast<uint8_t>((Step + 1) % 5);
		return true;
	}
};

#endif
