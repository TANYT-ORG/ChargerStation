/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <spatial/Layout.hxx>

namespace sui {
	struct VContainerImpl {
		std::pair<float, uint32_t> calcShrinkInfo(auto& wrapper) const {
			float result = 0.0f;
			uint32_t count = 0;
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;

				auto& control = cell.control();
				auto& layout = cell.layout();

				if constexpr (props_t::shrink_value.y) {
					result += layout.size().y;
					count++;
				}
			});
			return { result, count };
		}

		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			using wrapper_t = std::decay_t<decltype(wrapper)>;

			float cursor = 0.0f;
			auto shrinks = calcShrinkInfo(wrapper);
			const float nsh = (layout.size().y - shrinks.first) / (wrapper_t::num_children - shrinks.second);
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;

				auto& lyt = cell.layout();

				auto height = nsh;
				if constexpr (props_t::shrink_value.y) {
					height = cell.control().layout().mMinSize.y;
				}

				lyt.setPos(layout.pos() + glm::vec2{ 0.0f, cursor });
				lyt.setSizeX(layout.size().x);
				lyt.setSizeY(height);

				cursor += height;
			});

			if (layout.isConfined()) {
				wrapper.forEach([&](auto& cell) {
					cell.control().layout().setMaxRegion(cell.control().layout().region());
				});
			}

			wrapper.calcChildLayouts(drawing, state);

			// Set our minimum size according to child cells
			layout.mMinSize = {};
			wrapper.forEach([&](auto& cell) {
				layout.mMinSize.x = glm::max(layout.mMinSize.x, cell.control().layout().mMinSize.x);
				layout.mMinSize.y += cell.control().layout().mMinSize.y;
			});
		}
	};
	static constexpr VContainerImpl VContainer;
}
