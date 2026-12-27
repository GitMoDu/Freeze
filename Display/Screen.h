#ifndef _DISPLAY_SCREEN_h
#define _DISPLAY_SCREEN_h

#include <IntegerGlassModules.h>

#include "PlotPanel.h"
#include "Toolbar.h"
#include "../Battery.h"

namespace Display
{
	using namespace IntegerGlass;

	namespace Constants
	{
		static constexpr uint8_t ToolbarWeight = 2, PlotWeight = 3;
	}

	namespace Layout
	{
		template<typename ParentLayout>
		using Vertical = Framework::Layout::VerticalWeighted<ParentLayout, Constants::ToolbarWeight, Constants::PlotWeight>;

		template<typename ParentLayout>
		using Plot = typename Vertical<ParentLayout>::template Cell<1>;

		template<typename ParentLayout>
		using Toolbar = typename Vertical<ParentLayout>::template Cell<0>;

		template<typename ParentLayout>
		using History = PlotPanel::Layout::Plot<Plot<ParentLayout>>;
	}

	template<typename ParentLayout, int8_t PlotMinimum, int8_t PlotMaximum>
	class View : public Framework::View::CompositeView<ParentLayout,
		PlotPanel::View<Layout::Plot<ParentLayout>, PlotMinimum, PlotMaximum>,
		Toolbar::View<Layout::Toolbar<ParentLayout>>>
	{
	private:
		using Base = Framework::View::CompositeView<ParentLayout,
			PlotPanel::View<Layout::Plot<ParentLayout>, PlotMinimum, PlotMaximum>,
			Toolbar::View<Layout::Toolbar<ParentLayout>>>;

	public:
		using TemperatureDataType = Temperature::Data<Layout::History<ParentLayout>::Width()>;
		static_assert(Layout::History<ParentLayout>::Width() + PlotPanel::Layout::Label<Layout::Plot<ParentLayout>>::Width()
			== PlotPanel::Layout::Content<Layout::Plot<ParentLayout>>::Width(), "Plot history excludes label width.");

	private:
		TemperatureDataType* Source = nullptr;
		Battery::Data* BatterySource = nullptr;

	public:
		void Bind(TemperatureDataType& source, Battery::Data& battery)
		{
			Source = &source;
			BatterySource = &battery;
		}

	protected:
		bool ViewStep(const uint32_t frameTime, const uint16_t) override
		{
			if (Source != nullptr && Source->HasTemperature())
			{
				Base::template view<0>().Bind(Source->GetHistory());
				Base::template view<1>().SetTemperature(Source->GetTemperature());
				Base::template view<1>().SetExtrema(Source->GetMinimum(), Source->GetMaximum());
			}
			if (BatterySource != nullptr && BatterySource->HasBattery())
				Base::template view<1>().SetBattery(BatterySource->GetLevel(), BatterySource->IsCharging());
			else
				Base::template view<1>().SetBatteryUnavailable(frameTime);
			return true;
		}
	};
}

#endif
