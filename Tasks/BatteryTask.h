#ifndef _BATTERY_TASK_h
#define _BATTERY_TASK_h

#include <TScheduler.hpp>
#include "../Battery.h"
#include "../ProjectConstants.h"

class BatteryTask : public TS::Task
{
private:
	Battery::Data& BatteryData;

public:
	BatteryTask(TS::Scheduler& scheduler, Battery::Data& batteryData)
		: TS::Task(ProjectConstants::BatterySamplingPeriod, TASK_FOREVER, &scheduler, false), BatteryData(batteryData) {}

	bool Callback() override
	{
		BatteryData.SetUnavailable();
		return true;
	}
};

#endif
