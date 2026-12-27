#ifndef _DISPLAY_TEMPERATURE_INDICATOR_h
#define _DISPLAY_TEMPERATURE_INDICATOR_h

#include <IntegerGlassModules.h>
#include "../TemperatureValue.h"

namespace Display
{
	namespace TemperatureIndicator
	{
		using namespace IntegerGlass;

		struct Font : Modules::Kit::Font::Bitmask::Sealant::FontType4x5
		{
			static glyph_t GetGlyph(const uint8_t character)
			{
				if (character == 'C')
				{
					static constexpr uint8_t Celsius[] PROGMEM = { 0x60, 0x80, 0x80, 0x80, 0x60 };
					return glyph_t{ Celsius, GetFontWidth(), GetFontHeight() };
				}
				if (character == '.')
				{
					static constexpr uint8_t Point[] PROGMEM = { 0, 0, 0, 0, 0x40 };
					return glyph_t{ Point, GetFontWidth(), GetFontHeight() };
				}
				return Modules::Kit::Font::Bitmask::Sealant::FontType4x5::GetGlyph(character);
			}
		};

		namespace Constants
		{
			static constexpr int16_t Left = 0, Top = 0, Right = 0, Bottom = 0;
			static constexpr int16_t UnitWidth = 7, CurrentUnitWidth = 10, Kerning = 1;
			static constexpr int16_t ValueUnitGap = 1;
			static constexpr uint8_t WideScaleX = 2, CompactScaleX = 1, ScaleY = 3;
			static constexpr int16_t DegreeRadiusPixels = 1;
			static constexpr int16_t DegreeInsetX = 0, DegreeInsetY = 1, CelsiusGap = 2;
		}

		namespace Layout
		{
			template<typename ParentLayout>
			using Content = Framework::Layout::Margin<ParentLayout, Constants::Left, Constants::Top, Constants::Right, Constants::Bottom>;

			template<typename ParentLayout, int16_t UnitWidth = Constants::UnitWidth>
			struct Unit : Content<ParentLayout>
			{
				static constexpr int16_t X() { return Content<ParentLayout>::X() + MaxValue<int16_t>(1, Content<ParentLayout>::Width() - UnitWidth); }
				static constexpr int16_t Width() { return MaxValue<int16_t>(1, Content<ParentLayout>::X() + Content<ParentLayout>::Width() - X()); }
			};

			template<typename ParentLayout, int16_t UnitWidth = Constants::UnitWidth>
			struct Value : Content<ParentLayout>
			{
				static constexpr int16_t Width() { return MaxValue<int16_t>(1, Unit<ParentLayout, UnitWidth>::X() - Content<ParentLayout>::X() - Constants::ValueUnitGap); }
			};

			template<typename ParentLayout, int16_t Radius, int16_t UnitWidth = Constants::UnitWidth>
			using Celsius = Framework::Layout::Margin<Unit<ParentLayout, UnitWidth>, 2 * Radius + Constants::CelsiusGap, 0, 0, 0>;
		}

		namespace Constants
		{
			template<typename ParentLayout>
			bool UseWideFont(const char* text)
			{
				int16_t count = 0;
				for (; *text != '\0'; ++text) ++count;
				return count * Font::GetFontWidth() * WideScaleX + MaxValue<int16_t>(0, count - 1) * Kerning
					<= Layout::Value<ParentLayout, CurrentUnitWidth>::Width();
			}

			template<typename ParentLayout>
			constexpr int16_t DegreeRadius()
			{
				return DegreeRadiusPixels;
			}

			template<typename ParentLayout>
			constexpr int16_t CurrentDegreeTopInset()
			{
				return (Layout::Unit<ParentLayout, CurrentUnitWidth>::Height() - Font::GetFontHeight() * ScaleY + 1) / 2;
			}
		}

		template<uint8_t ScaleX>
		using Style = Framework::Image::TemplateImageStyle<Framework::Layout::AlignmentEnum::MiddleRight,
			true, RGB_COLOR_BLACK, ScaleX, Constants::ScaleY>;

		template<typename ParentLayout, uint8_t ScaleX>
		using ValueView = Framework::Text::Bitmask::TextView<
			typename Framework::AutoDimension::ByLayout<Layout::Value<ParentLayout, Constants::CurrentUnitWidth>>::dimension_t,
			Layout::Value<ParentLayout, Constants::CurrentUnitWidth>, Font, Style<ScaleX>>;

		using UnitStyle = Framework::Image::TemplateImageStyle<Framework::Layout::AlignmentEnum::MiddleLeft,
			true, RGB_COLOR_BLACK, Constants::WideScaleX, Constants::ScaleY>;

		template<typename ParentLayout, int16_t Radius = Constants::DegreeRadius<ParentLayout>(), int16_t TopInset = Constants::DegreeInsetY, int16_t UnitWidth = Constants::UnitWidth>
		class DegreeCircle : public Framework::Shader::Geometry::CircleLineShader<
			typename Framework::AutoDimension::ByLayout<Layout::Unit<ParentLayout, UnitWidth>>::dimension_t>
		{
		private:
			using Base = Framework::Shader::Geometry::CircleLineShader<
				typename Framework::AutoDimension::ByLayout<Layout::Unit<ParentLayout, UnitWidth>>::dimension_t>;

		public:
			using DrawableLayout = Layout::Unit<ParentLayout, UnitWidth>;
			DegreeCircle() : Base(0, 0, DrawableLayout::Width(), DrawableLayout::Height()) {}

			void Draw(IFrameBuffer* frame)
			{
				Base::Prepare(DrawableLayout::X(), DrawableLayout::Y());
				Base::CircleLine(frame, Radius + Constants::DegreeInsetX, Radius + TopInset, Radius);
			}
		};

		template<typename ParentLayout, int16_t Radius = Constants::DegreeRadius<ParentLayout>(), int16_t TopInset = Constants::DegreeInsetY, int16_t UnitWidth = Constants::UnitWidth>
		using DegreeView = Framework::View::DrawablesView<Layout::Unit<ParentLayout, UnitWidth>, DegreeCircle<ParentLayout, Radius, TopInset, UnitWidth>>;

		template<typename ParentLayout, int16_t Radius = Constants::DegreeRadius<ParentLayout>()>
		using UnitView = Framework::Text::Bitmask::TextView<
			typename Framework::AutoDimension::ByLayout<Layout::Celsius<ParentLayout, Radius, Constants::CurrentUnitWidth>>::dimension_t,
			Layout::Celsius<ParentLayout, Radius, Constants::CurrentUnitWidth>, Font, UnitStyle>;

		template<typename ParentLayout, int16_t Radius = Constants::DegreeRadius<ParentLayout>()>
		class View : public Framework::View::CompositeView<ParentLayout,
			ValueView<ParentLayout, Constants::WideScaleX>, ValueView<ParentLayout, Constants::CompactScaleX>,
			UnitView<ParentLayout, Radius>, DegreeView<ParentLayout, Radius, Constants::CurrentDegreeTopInset<ParentLayout>(), Constants::CurrentUnitWidth>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout,
				ValueView<ParentLayout, Constants::WideScaleX>, ValueView<ParentLayout, Constants::CompactScaleX>,
				UnitView<ParentLayout, Radius>, DegreeView<ParentLayout, Radius, Constants::CurrentDegreeTopInset<ParentLayout>(), Constants::CurrentUnitWidth>>;
			static_assert(Layout::Value<ParentLayout, Constants::CurrentUnitWidth>::Width() >= 6 * Font::GetFontWidth() + 5 * Constants::Kerning,
				"Temperature value area is too narrow for the signed deci-degree range.");
			static_assert(Layout::Celsius<ParentLayout, Radius, Constants::CurrentUnitWidth>::Width() >= Font::GetFontWidth() * Constants::WideScaleX,
				"Temperature unit area is too narrow for the Celsius glyph.");
			static_assert(Layout::Content<ParentLayout>::Height() >= Font::GetFontHeight() * Constants::ScaleY,
				"Temperature area is too short for the bitmask font.");
			char Text[Temperature::TextCapacity] = "--";
			int16_t LastTemperature = 0;
			bool HasTemperature = false;

			void RefreshText()
			{
				const bool wide = Constants::UseWideFont<ParentLayout>(Text);
				Base::template view<0>().Drawable().SetText(wide ? Text : static_cast<const char*>(nullptr));
				Base::template view<1>().Drawable().SetText(wide ? static_cast<const char*>(nullptr) : Text);
			}

		public:
			View() : Base()
			{
				Base::template view<0>().SetKerningWidth(Constants::Kerning);
				Base::template view<1>().SetKerningWidth(Constants::Kerning);
				RefreshText();
				Base::template view<2>().Drawable().SetText(F("C"));
			}

			void SetTemperature(const int16_t celsius)
			{
				if (HasTemperature && celsius == LastTemperature) return;
				LastTemperature = celsius;
				HasTemperature = true;
				Temperature::Format(celsius, Text);
				RefreshText();
			}
		};
	}
}

#endif
