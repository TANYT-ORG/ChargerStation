/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <util/poof.hxx>

namespace sui {
	template<
		bool left_v = false,
		bool top_v = false,
		bool right_v = false,
		bool bottom_v = false
	>
	struct FloatContainerImpl {
		template<bool new_left_v = true>
		consteval decltype(auto) left() const {
			return sui::poof<FloatContainerImpl<new_left_v, top_v, right_v, bottom_v>>();
		}
		template<bool new_top_v = true>
		consteval decltype(auto) top() const {
			return sui::poof<FloatContainerImpl<left_v, new_top_v, right_v, bottom_v>>();
		}
		template<bool new_right_v = true>
		consteval decltype(auto) right() const {
			return sui::poof<FloatContainerImpl<left_v, top_v, new_right_v, bottom_v>>();
		}
		template<bool new_bottom_v = true>
		consteval decltype(auto) bottom() const {
			return sui::poof<FloatContainerImpl<left_v, top_v, right_v, new_bottom_v>>();
		}

		void calcLayout(auto& drawing, auto& state, Layout& layout, auto& wrapper) {
			wrapper.forEach([&](auto& cell) {
				Layout& lyt = cell.control().layout();

				if constexpr (left_v) {
					lyt.setPosX(layout.pos().x);
				}
				if constexpr (top_v) {
					lyt.setPosY(layout.pos().y);
				}
				if constexpr (right_v) {
					lyt.setPosX(layout.pos().x + (layout.size().x - lyt.size().x));
				}
				if constexpr (bottom_v) {
					lyt.setPosY(layout.pos().y + (layout.size().y - lyt.size().y));
				}
			});
			wrapper.calcChildLayouts(drawing, state);
		}
	};
	static constexpr FloatContainerImpl<> FloatContainer;
}