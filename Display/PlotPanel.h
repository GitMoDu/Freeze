#ifndef _DISPLAY_PLOT_PANEL_h
#define _DISPLAY_PLOT_PANEL_h

#include "Plot.h"
#include "TemperatureScale.h"

namespace Display
{
	namespace PlotPanel
	{
		using namespace IntegerGlass;

		namespace Constants
		{
			static constexpr int16_t Left = 0, Top = 0, Right = 0, Bottom = 0;
			static constexpr uint8_t PlotWeight = 7, LabelWeight = 1;
		}

		namespace Layout
		{
			template<typename ParentLayout>
			using Content = Framework::Layout::Margin<ParentLayout, Constants::Left, Constants::Top, Constants::Right, Constants::Bottom>;

			template<typename ParentLayout>
			using Split = Framework::Layout::HorizontalWeighted<Content<ParentLayout>, Constants::PlotWeight, Constants::LabelWeight>;

			template<typename ParentLayout>
			using Label = typename Split<ParentLayout>::template Cell<1>;

			template<typename ParentLayout>
			using Plot = typename Split<ParentLayout>::template Cell<0>;
		}

		template<typename ParentLayout, int8_t Minimum, int8_t Maximum>
		class View : public Framework::View::CompositeView<ParentLayout,
			Plot::View<Layout::Plot<ParentLayout>, Minimum, Maximum>, TemperatureScale::View<Layout::Label<ParentLayout>, Minimum, Maximum>>
		{
		private:
			using Base = Framework::View::CompositeView<ParentLayout,
				Plot::View<Layout::Plot<ParentLayout>, Minimum, Maximum>, TemperatureScale::View<Layout::Label<ParentLayout>, Minimum, Maximum>>;

		public:
			void Bind(Plot::Samples<Layout::Plot<ParentLayout>>& samples)
			{
				Base::template view<0>().Bind(samples);
			}
		};
	}
}

#endif
