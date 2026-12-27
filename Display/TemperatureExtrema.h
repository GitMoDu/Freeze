#ifndef _DISPLAY_TEMPERATURE_EXTREMA_h
#define _DISPLAY_TEMPERATURE_EXTREMA_h

#include "TemperatureIndicator.h"

namespace Display
{
	namespace TemperatureExtrema
	{
		using namespace IntegerGlass;

		using Font = TemperatureIndicator::Font;

		namespace Constants
		{
			static constexpr uint8_t IndicatorWeight = 7, LabelWeight = 3;
			static constexpr int16_t Kerning = 1, LabelGap = 2, DegreeRadius = 1, DegreeTopInset = 0;
		}

		namespace Layout
		{
			template<typename ParentLayout>
			using Split = Framework::Layout::HorizontalWeighted<ParentLayout, Constants::IndicatorWeight, Constants::LabelWeight>;

			template<typename ParentLayout>
			struct Indicator : Split<ParentLayout>::template Cell<0>
			{
				static constexpr int16_t Height() { return Font::GetFontHeight(); }
				static constexpr int16_t Y() { return ParentLayout::Y() + (ParentLayout::Height() - Height()) / 2; }
			};

			template<typename ParentLayout>
			using Value = TemperatureIndicator::Layout::Value<Indicator<ParentLayout>>;

			template<typename ParentLayout>
			using Celsius = TemperatureIndicator::Layout::Celsius<Indicator<ParentLayout>, Constants::DegreeRadius>;

			template<typename ParentLayout>
			struct Label : Framework::Layout::Margin<typename Split<ParentLayout>::template Cell<1>, Constants::LabelGap>
			{
				static constexpr int16_t Y() { return Indicator<ParentLayout>::Y(); }
				static constexpr int16_t Height() { return Indicator<ParentLayout>::Height(); }
			};
		}

		template<typename ParentLayout>
		using ValueView = Framework::Text::Bitmask::TextView<
			typename Framework::AutoDimension::ByLayout<Layout::Value<ParentLayout>>::dimension_t,
			Layout::Value<ParentLayout>, Font,
			Framework::Image::TemplateImageStyle<Framework::Layout::AlignmentEnum::MiddleRight>>;

		template<typename ParentLayout>
		using UnitView = Framework::Text::Bitmask::TextView<
			typename Framework::AutoDimension::ByLayout<Layout::Celsius<ParentLayout>>::dimension_t,
			Layout::Celsius<ParentLayout>, Font,
			Framework::Image::TemplateImageStyle<Framework::Layout::AlignmentEnum::MiddleLeft>>;

		template<typename ParentLayout>
		using LabelView = Framework::Text::Bitmask::TextView<
			typename Framework::AutoDimension::ByLayout<Layout::Label<ParentLayout>>::dimension_t,
			Layout::Label<ParentLayout>, Font,
			Framework::Image::TemplateImageStyle<Framework::Layout::AlignmentEnum::MiddleLeft>>;

		template<typename ParentLayout>
		using DegreeView = TemperatureIndicator::DegreeView<Layout::Indicator<ParentLayout>, Constants::DegreeRadius, Constants::DegreeTopInset>;

		template<typename ParentLayout, bool IsMaximum>
		class View : public Framework::View::CompositeView<ParentLayout,
			ValueView<ParentLayout>, UnitView<ParentLayout>,
			DegreeView<ParentLayout>, LabelView<ParentLayout>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout,
				ValueView<ParentLayout>, UnitView<ParentLayout>,
				DegreeView<ParentLayout>, LabelView<ParentLayout>>;
			static_assert(Layout::Value<ParentLayout>::Width() >= 6 * Font::GetFontWidth() + 5 * Constants::Kerning,
				"Extrema value area is too narrow for spaced deci-degrees.");
			static_assert(Layout::Label<ParentLayout>::Width() >= 3 * Font::GetFontWidth() + 2 * Constants::Kerning,
				"Extrema label area is too narrow.");
			bool HasReading = false;
			char Text[Temperature::TextCapacity]{};

		public:
			bool IsVisible() const { return HasReading && Base::IsVisible(); }

			View() : Base()
			{
				Base::template view<0>().SetKerningWidth(Constants::Kerning);
				Base::template view<1>().Drawable().SetText(F("C"));
				auto& label = Base::template view<3>();
				label.SetKerningWidth(Constants::Kerning);
				label.Drawable().SetText(IsMaximum ? F("MAX") : F("MIN"));
			}

			void SetNumber(const int16_t value)
			{
				Temperature::Format(value, Text);
				Base::template view<0>().Drawable().SetText(Text);
				HasReading = true;
			}
		};
	}
}

#endif
