/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/vec2.hpp>

namespace sui {
	template<
		glm::bvec2 shrink_v = glm::bvec2{true}
	>
	struct ShrinkContainerImpl {
		template<glm::bvec2 new_shrink_v = glm::bvec2{true}>
		consteval decltype(auto) shrink() const {
			return sui::poof<ShrinkContainerImpl<new_shrink_v>>();
		}
		template<bool shrink_x_v = true>
		consteval decltype(auto) shrink_x() const {
			return shrink<glm::bvec2{shrink_x_v, shrink_v.y}>();
		}
		template<bool shrink_y_v = true>
		consteval decltype(auto) shrink_y() const {
			return shrink<glm::bvec2{shrink_v.x, shrink_y_v}>();
		}

		void calcLayout(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			if constexpr (glm::all(shrink_v)) {
				layout.setSize(layout.mMinSize);
			} else if constexpr (shrink_v.x) {
				layout.setSizeX(layout.mMinSize.x);
			} else if constexpr (shrink_v.y) {
				layout.setSizeY(layout.mMinSize.y);
			}

			wrapper.calcChildLayouts(drawing, state);
		}
	};
	static constexpr ShrinkContainerImpl ShrinkContainer;
}