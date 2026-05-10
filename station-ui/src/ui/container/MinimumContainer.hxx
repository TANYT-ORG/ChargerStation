/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <util/poof.hxx>

#include <glm/vec2.hpp>

namespace sui {
	template<glm::vec2 min_size_v = {}>
	struct MinimumContainerImpl {
		template<glm::vec2 new_min_size_v>
		consteval decltype(auto) size() const {
			return sui::poof<MinimumContainerImpl<new_min_size_v>>();
		}

		void calcLayout(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			wrapper.forEach([&](auto& cell) {
				cell.control().layout() = layout;
			});

			wrapper.calcChildLayouts(drawing, state);

			layout.mMinSize = {};
			wrapper.forEach([&](auto& cell) {
				layout.mMinSize = glm::max(layout.mMinSize, cell.control().layout().mMinSize);
			});
			layout.mMinSize = glm::max(layout.mMinSize, min_size_v);
		}
	};
	static constexpr MinimumContainerImpl<> MinimumContainer;
}