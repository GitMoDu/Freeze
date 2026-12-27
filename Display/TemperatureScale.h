#ifndef _DISPLAY_TEMPERATURE_SCALE_h
#define _DISPLAY_TEMPERATURE_SCALE_h

#include <IntegerGlassModules.h>

namespace Display
{
	namespace TemperatureScale
	{
		using namespace IntegerGlass;
		using Font = Modules::Kit::Font::Bitmask::Sealant::FontType4x5;

		namespace Constants
		{
			static constexpr int16_t AxisWidth = 1, TickHeight = 1, MajorTickWidth = 4, MinorTickWidth = 2;
			static constexpr int16_t LabelInset = 4, LabelMaxHeight = 8, Kerning = 1;
			static constexpr uint8_t TickIntervals = 4, LabelCount = 3;
		}

		namespace Layout
		{
			template<typename ParentLayout>
			struct Axis : ParentLayout
			{
				static constexpr int16_t Width() { return Constants::AxisWidth; }
			};

			template<typename ParentLayout, uint8_t Index>
			struct Tick : ParentLayout
			{
				static constexpr int16_t Y() { return ParentLayout::Y() + (ParentLayout::Height() - 1) * Index / Constants::TickIntervals; }
				static constexpr int16_t Width() { return MinValue<int16_t>(ParentLayout::Width(), Index % 2 == 0 ? Constants::MajorTickWidth : Constants::MinorTickWidth); }
				static constexpr int16_t Height() { return Constants::TickHeight; }
			};

			template<typename ParentLayout, uint8_t Index>
			struct Label : ParentLayout
			{
				static constexpr int16_t X() { return ParentLayout::X() + Constants::LabelInset; }
				static constexpr int16_t Width() { return MaxValue<int16_t>(1, ParentLayout::Width() - Constants::LabelInset); }
				static constexpr int16_t Height() { return MaxValue<int16_t>(1, MinValue<int16_t>(Constants::LabelMaxHeight, ParentLayout::Height() / Constants::LabelCount)); }
				static constexpr int16_t Y()
				{
					return ParentLayout::Y() + (Index == 0 ? 0 : Index == 2 ? ParentLayout::Height() - Height()
						: (ParentLayout::Height() - Height()) / 2);
				}
			};
		}

		template<typename ParentLayout>
		using Line = Modules::Kit::Drawable::Shape::RectangleFill<
			typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t, ParentLayout>;

		template<typename ParentLayout>
		using LinesView = Framework::View::DrawablesView<ParentLayout,
			Line<Layout::Axis<ParentLayout>>, Line<Layout::Tick<ParentLayout, 0>>,
			Line<Layout::Tick<ParentLayout, 1>>, Line<Layout::Tick<ParentLayout, 2>>,
			Line<Layout::Tick<ParentLayout, 3>>, Line<Layout::Tick<ParentLayout, 4>>>;

		template<typename ParentLayout, uint8_t Index>
		using LabelView = Framework::Text::Bitmask::NumberView<
			typename Framework::AutoDimension::ByLayout<Layout::Label<ParentLayout, Index>>::dimension_t,
			Layout::Label<ParentLayout, Index>, int16_t, Font,
			Framework::Image::TemplateImageStyle<Index == 0 ? Framework::Layout::AlignmentEnum::TopRight
				: Index == 2 ? Framework::Layout::AlignmentEnum::BottomRight : Framework::Layout::AlignmentEnum::MiddleRight>>;

		template<typename ParentLayout, int8_t Minimum, int8_t Maximum>
		class View : public Framework::View::CompositeView<ParentLayout, LinesView<ParentLayout>,
			LabelView<ParentLayout, 0>, LabelView<ParentLayout, 1>, LabelView<ParentLayout, 2>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout, LinesView<ParentLayout>,
				LabelView<ParentLayout, 0>, LabelView<ParentLayout, 1>, LabelView<ParentLayout, 2>>;
			static_assert(Minimum < Maximum, "Temperature scale minimum must be less than maximum.");

			template<uint8_t Index>
			void SetLabel(const int16_t value)
			{
				auto& label = Base::template view<Index + 1>();
				label.SetKerningWidth(Constants::Kerning);
				label.Drawable().SetNumber(value);
			}

		public:
			View() : Base()
			{
				SetLabel<0>(Maximum);
				SetLabel<1>((static_cast<int16_t>(Minimum) + Maximum) / 2);
				SetLabel<2>(Minimum);
			}
		};
	}
}

#endif
