/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/Rect.hxx>
#include <spatial/Layout.hxx>

namespace sui {
	struct HContainerImpl {
		std::pair<float, uint32_t> calcShrinkInfo(auto& wrapper) const {
			float result = 0.0f;
			uint32_t count = 0;
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;

				auto& control = cell.control();
				auto& layout = cell.layout();

				if constexpr (props_t::shrink_value.x) {
					result += layout.size().x;
					count++;
				}
			});
			return { result, count };
		}

		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			using wrapper_t = std::decay_t<decltype(wrapper)>;

			float cursor = 0.0f;
			auto shrinks = calcShrinkInfo(wrapper);
			const float nsw = (layout.size().x - shrinks.first) / (wrapper_t::num_children - shrinks.second);
			wrapper.rforEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;

				auto& lyt = cell.layout();

				auto width = nsw;
				if constexpr (props_t::shrink_value.x) {
					width = cell.control().layout().mMinSize.x;
				}

				lyt.setPos(layout.pos() + glm::vec2{ cursor, 0.0f });
				lyt.setSizeX(width);
				lyt.setSizeY(layout.size().y);

				cursor += width;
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
				layout.mMinSize.x += glm::max(cell.control().layout().mMinSize.x, 0.0f);
				layout.mMinSize.y = glm::max(layout.mMinSize.y, cell.control().layout().mMinSize.y);
			});
		}
	};
	static constexpr HContainerImpl HContainer;
}
