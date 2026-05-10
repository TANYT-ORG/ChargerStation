/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <util/poof.hxx>

#include <glm/vec2.hpp>

namespace sui {
	template<glm::vec2 spacing = glm::vec2{5.0f}>
	struct SpacerImpl {
		template<glm::vec2 new_spacing>
		consteval decltype(auto) space() const {
			return sui::poof<SpacerImpl<new_spacing>>();
		}

		void calcLayout(auto& ctx, auto& state, auto& layout, auto& wrapper) {
			layout.mMinSize = spacing;
			layout.setSize(layout.mMinSize);
		}
	};
	static constexpr SpacerImpl<> Spacer;
}