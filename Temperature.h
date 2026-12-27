#ifndef _TEMPERATURE_h
#define _TEMPERATURE_h

#include <Modules/Plot/Data.h>
#include "TemperatureValue.h"

namespace Temperature
{
	template<IntegerGlass::Modules::Plot::count_t SampleCount>
	class Data
	{
	public:
		using Samples = IntegerGlass::Modules::Plot::Data::CircularBuffer<int16_t, SampleCount>;

	private:
		Samples History{};
		int16_t Latest = 0;
		int16_t Minimum = 0;
		int16_t Maximum = 0;
		bool HasReading = false;

	public:
		bool Publish(const int16_t celsius)
		{
			if (!HasReading)
				History.SetAll(celsius);
			else
				History.Push(celsius);
			Latest = celsius;
			Minimum = celsius;
			Maximum = celsius;
			for (IntegerGlass::Modules::Plot::count_t index = 0; index < SampleCount; ++index)
			{
				const int16_t sample = History.Get(index);
				if (sample < Minimum) Minimum = sample;
				if (sample > Maximum) Maximum = sample;
			}
			HasReading = true;
			return true;
		}

		bool HasTemperature() const { return HasReading; }
		int16_t GetTemperature() const { return Latest; }
		int16_t GetMinimum() const { return Minimum; }
		int16_t GetMaximum() const { return Maximum; }
		Samples& GetHistory() { return History; }
	};
}

#endif
