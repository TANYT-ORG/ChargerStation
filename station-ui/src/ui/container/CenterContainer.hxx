/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/common.hpp>

namespace sui {
	struct CenterContainerImpl {
		void calcLayout(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			wrapper.calcChildLayouts(drawing, state);

			wrapper.forEach([&](auto& cell) {
				auto& lyt = cell.control().layout();
				lyt.setPos(layout.pos() + ((layout.size() * 0.5f) - (cell.control().layout().size() * 0.5f)));
			});

			layout.mMinSize = {};
			wrapper.forEach([&](auto& cell) {
				auto& lyt = cell.control().layout();
				layout.mMinSize = glm::max(layout.mMinSize, lyt.mMinSize);
			});
		}
	};
	static constexpr CenterContainerImpl CenterContainer{};
}