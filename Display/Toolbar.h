#ifndef _DISPLAY_TOOLBAR_h
#define _DISPLAY_TOOLBAR_h

#include <IntegerGlassModules.h>
#include "TemperatureIndicator.h"
#include "TemperatureExtrema.h"

namespace Display
{
	using namespace IntegerGlass;

	namespace Toolbar
	{
		namespace Constants
		{
			static constexpr int16_t ContentLeft = 0, ContentTop = 1, ContentRight = 0, ContentBottom = 0;
			static constexpr int16_t BatteryLeft = 3, BatteryTop = 0, BatteryRight = 0, BatteryBottom = 13;
			static constexpr int16_t CurrentShiftX = 0, CurrentShiftY = -3;
			static constexpr int16_t ExtremaShiftX = -4, ExtremaShiftY = -2;
			static constexpr uint8_t CurrentWeight = 11, ExtremaWeight = 13, BatteryWeight = 7;
			static constexpr uint8_t ExtremaRows = 2, BatteryBars = 4;
			static constexpr uint32_t BatteryUnavailableHalfPeriod = 500000;
			static constexpr UFraction16::scalar_t BatteryBorder = UFraction16::GetScalar<int16_t>(1, 9);
			static constexpr UFraction16::scalar_t BatteryGap = UFraction16::GetScalar<int16_t>(1, 9);
			static constexpr UFraction16::scalar_t BatteryBody = UFraction16::GetScalar<int16_t>(14, 20);
			static constexpr UFraction16::scalar_t BatteryTerminal = UFraction16::GetScalar<int16_t>(5, 29);
		}

		namespace Layout
		{
			template<typename ParentLayout>
			using Content = Framework::Layout::Margin<ParentLayout,
				Constants::ContentLeft, Constants::ContentTop, Constants::ContentRight, Constants::ContentBottom>;

			template<typename ParentLayout>
			using BatteryMargin = Framework::Layout::Margin<ParentLayout,
				Constants::BatteryLeft, Constants::BatteryTop, Constants::BatteryRight, Constants::BatteryBottom>;

			template<typename ParentLayout>
			using Spans = Framework::Layout::HorizontalWeighted<Content<ParentLayout>,
				Constants::CurrentWeight, Constants::ExtremaWeight, Constants::BatteryWeight>;

			template<typename ParentLayout>
			using CurrentTranslate = Framework::Layout::Translate<ParentLayout, Constants::CurrentShiftX, Constants::CurrentShiftY>;

			template<typename ParentLayout>
			using Current = CurrentTranslate<typename Spans<ParentLayout>::template Cell<0>>;

			template<typename ParentLayout>
			using Extrema = Framework::Layout::Grid<typename Spans<ParentLayout>::template Cell<1>, 1, Constants::ExtremaRows>;

			template<typename ParentLayout>
			using ExtremaTranslate = Framework::Layout::Translate<ParentLayout, Constants::ExtremaShiftX, Constants::ExtremaShiftY>;

			template<typename ParentLayout>
			using Maximum = ExtremaTranslate<typename Extrema<ParentLayout>::template Cell<0, 0>>;

			template<typename ParentLayout>
			using Minimum = ExtremaTranslate<typename Extrema<ParentLayout>::template Cell<0, 1>>;

			template<typename ParentLayout>
			using BatteryRaw = typename Spans<ParentLayout>::template Cell<2>;

			template<typename ParentLayout>
			using Battery = BatteryMargin<BatteryRaw<ParentLayout>>;
		}

		using BatteryStyle = Modules::BatteryIndicator::TemplateBatteryStyle<true,
			Modules::BatteryIndicator::OrientationEnum::LeftToRight,
			Constants::BatteryBars,
			Modules::BatteryIndicator::Constants::DefaultChargeAnimationPeriod,
			Constants::BatteryBorder, Constants::BatteryGap, Constants::BatteryBody, Constants::BatteryTerminal
		>;

		template<typename ParentLayout>
		using BatteryView = Modules::BatteryIndicator::View<
			typename Framework::AutoDimension::ByLayout<Layout::Battery<ParentLayout>>::dimension_t,
			Layout::Battery<ParentLayout>, BatteryStyle>;

		template<typename ParentLayout>
		class View : public Framework::View::CompositeView<ParentLayout,
			TemperatureIndicator::View<Layout::Current<ParentLayout>>,
			BatteryView<ParentLayout>, TemperatureExtrema::View<Layout::Maximum<ParentLayout>, true>,
			TemperatureExtrema::View<Layout::Minimum<ParentLayout>, false>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout,
				TemperatureIndicator::View<Layout::Current<ParentLayout>>,
				BatteryView<ParentLayout>, TemperatureExtrema::View<Layout::Maximum<ParentLayout>, true>,
				TemperatureExtrema::View<Layout::Minimum<ParentLayout>, false>>;
			static_assert(Layout::Current<ParentLayout>::X() + Layout::Current<ParentLayout>::Width()<= Layout::Maximum<ParentLayout>::X() + 4,
				"Current temperature overlaps extrema.");
			static_assert(Layout::Maximum<ParentLayout>::X() + Layout::Maximum<ParentLayout>::Width() <= Layout::Battery<ParentLayout>::X(),
				"Extrema area overlaps the battery.");

			uint32_t BatteryBlinkTimestamp = 0;
			bool BatteryUnavailable = false;

		public:
			View() : Base() { Base::template view<1>().Visible = false; }

			void SetTemperature(const int16_t celsius)
			{
				Base::template view<0>().SetTemperature(celsius);
			}

			void SetExtrema(const int16_t minimum, const int16_t maximum)
			{
				Base::template view<2>().SetNumber(maximum);
				Base::template view<3>().SetNumber(minimum);
			}

			void SetBattery(const uint8_t level, const bool charging)
			{
				auto& battery = Base::template view<1>();
				battery.SetLevel(level);
				battery.SetCharging(charging);
				battery.Visible = true;
				BatteryUnavailable = false;
			}

			void SetBatteryUnavailable(const uint32_t frameTime)
			{
				auto& battery = Base::template view<1>();
				battery.SetLevel(0);
				battery.SetCharging(false);
				if (!BatteryUnavailable)
				{
					BatteryUnavailable = true;
					BatteryBlinkTimestamp = frameTime;
					battery.Visible = true;
				}
				else
				{
					const uint32_t phases = (frameTime - BatteryBlinkTimestamp) / Constants::BatteryUnavailableHalfPeriod;
					if (phases % 2 != 0) battery.Visible = !battery.Visible;
					BatteryBlinkTimestamp += phases * Constants::BatteryUnavailableHalfPeriod;
				}
			}
		};
	}
}

#endif
