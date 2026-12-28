#ifndef _PROJECT_CONSTANTS_h
#define _PROJECT_CONSTANTS_h

#include <stdint.h>

namespace ProjectConstants
{
	// Periods are in milliseconds. Temperature period is measured between conversion starts.
	static constexpr uint32_t TemperatureSamplingPeriod = 3 * 1000;
	static constexpr uint32_t TemperatureTaskPeriod = 25;
	static constexpr uint32_t TemperatureLogPeriod = 3000;
	static constexpr uint32_t MockTemperatureSamplingPeriod = 500;
	static constexpr uint32_t BatterySamplingPeriod = 2000;
	static constexpr uint32_t DisplayPeriod = 40000;

	// Approximate single-cell Li-ion indicator endpoints, not protection thresholds.
	static constexpr uint32_t BatteryEmptyMillivolts = 3000;
	static constexpr uint32_t BatteryFullMillivolts = 4200;
	static_assert(BatteryEmptyMillivolts < BatteryFullMillivolts, "Battery voltage range must be increasing.");

	static constexpr uint8_t BacklightDutyPercent = 5;
	static_assert(BacklightDutyPercent <= 100, "Backlight duty must be between 0 and 100 percent.");
	static constexpr uint32_t BacklightPwmFrequencyHz = 80000;

	// Visible temperature plot bounds in whole degrees Celsius.
	static constexpr int8_t PlotMinimum = -30;
	static constexpr int8_t PlotMaximum = 30;
	static_assert(PlotMinimum < PlotMaximum, "Plot minimum must be less than maximum.");
}

#endif
