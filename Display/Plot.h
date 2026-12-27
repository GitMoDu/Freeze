#ifndef _DISPLAY_PLOT_h
#define _DISPLAY_PLOT_h

#include <IntegerGlassModules.h>
#include <Modules/Kit/Drawable/Shape/Rectangle.h>
#include <Modules/Kit/Shader/Transform/DitherMask.h>
#include "../Temperature.h"

namespace Display
{
	using namespace IntegerGlass;

	namespace Plot
	{
		namespace Constants
		{
			static constexpr uint8_t LineThickness = 2, SegmentSpacing = 0, ZeroHeight = 1;
			static constexpr uint8_t DashLength = 4, DashPeriod = 8;
			static constexpr uint32_t RollInterval = 100000;
		}

		template<typename ParentLayout>
		using Style = Modules::Plot::TemplatePlotStyle<
			ParentLayout::Width(), int16_t,
			Modules::Plot::PlotOrientationEnum::HorizontalLeftToRight,
			Modules::Plot::PlotTypeEnum::Line,
			Constants::LineThickness,
			Constants::SegmentSpacing>;
		template<typename ParentLayout>
		using Samples = typename Temperature::Data<ParentLayout::Width()>::Samples;

		namespace Layout
		{
			template<typename ParentLayout, int8_t Minimum, int8_t Maximum>
			struct Zero : ParentLayout
			{
				static_assert(Minimum < Maximum, "Plot minimum must be less than maximum.");
				static constexpr int16_t Bottom()
				{
					return ParentLayout::Height() - MinValue<int16_t>(Style<ParentLayout>::LineThickness, ParentLayout::Height());
				}
				static constexpr int16_t Y()
				{
					// Match the native line plot's scaling, including its stroke allowance.
					return ParentLayout::Y() + Bottom() - static_cast<int32_t>(LimitValue<int16_t>(0, Minimum, Maximum) - Minimum) * Bottom() / (Maximum - Minimum);
				}
				static constexpr int16_t Height() { return Constants::ZeroHeight; }
			};
		}

		template<typename dimension_t, int8_t Minimum, int8_t Maximum>
		class ZeroSource
		{
		private:
			uint8_t Phase = 0;

		public:
			void SetTime(const uint32_t frameTime) { Phase = static_cast<uint8_t>((frameTime / Constants::RollInterval) % Constants::DashPeriod); }
			rgb_color_t Source(const dimension_t x, const dimension_t /*y*/)
			{
				return Minimum <= 0 && Maximum >= 0 && (static_cast<uint32_t>(x) + Constants::DashPeriod - Phase) % Constants::DashPeriod < Constants::DashLength
					? RGB_COLOR_WHITE : RGB_COLOR_BLACK;
			}
		};

		template<typename ParentLayout, int8_t Minimum, int8_t Maximum>
		using Background = Modules::Kit::Drawable::Shape::RectangleFill<
			typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t,
			Layout::Zero<ParentLayout, Minimum, Maximum>,
			Framework::Shader::Pixel::TemplateShader<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t,
				ZeroSource<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t, Minimum, Maximum>,
				Framework::Shader::Color::NoShader<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t>,
				Modules::Kit::Shader::Transform::CheckerboardMask<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t>>>;

		template<typename ParentLayout>
		using Series = Modules::Plot::Drawable::TemplatePlot<
			typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t,
			ParentLayout, Style<ParentLayout>,
			Framework::Shader::Color::NoShader<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t>,
			Framework::Shader::Transform::NoTransform<typename Framework::AutoDimension::ByLayout<ParentLayout>::dimension_t>,
			Framework::Shader::Pixel::BlendModeEnum::Replace, Samples<ParentLayout>>;

		template<typename ParentLayout, int8_t Minimum, int8_t Maximum>
		class View : public Framework::View::CompositeView<ParentLayout,
			Framework::View::DrawablesView<Layout::Zero<ParentLayout, Minimum, Maximum>, Background<ParentLayout, Minimum, Maximum>>,
			Framework::View::DrawablesView<ParentLayout, Series<ParentLayout>>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout,
				Framework::View::DrawablesView<Layout::Zero<ParentLayout, Minimum, Maximum>, Background<ParentLayout, Minimum, Maximum>>,
				Framework::View::DrawablesView<ParentLayout, Series<ParentLayout>>>;

		protected:
			bool ViewStep(const uint32_t frameTime, const uint16_t frameCounter) override
			{
				auto& background = Base::template view<0>().template drawable<0>();
				background.ColorSource.SetTime(frameTime);
				background.TransformShader.SetMaskPhase(static_cast<uint8_t>(frameCounter & 1));
				return true;
			}

		public:
			View() : Base() { Base::template view<1>().template drawable<0>().SetRange(static_cast<int16_t>(Minimum) * Temperature::CentiDegreesPerDegree, static_cast<int16_t>(Maximum) * Temperature::CentiDegreesPerDegree); }
			void Bind(Samples<ParentLayout>& samples) { Base::template view<1>().template drawable<0>().Bind(samples); }
		};
	}
}

#endif
