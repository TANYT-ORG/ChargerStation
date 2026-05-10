/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <concepts>

namespace sdu {
	struct Drawing;
}

namespace sui {
	// A CalcUnit is just a struct with a static calc func that takes the Drawing&
	template <typename unit_t, typename... args_t>
	concept IsCalcUnit = requires(sdu::Drawing& drawing, args_t&&... args) {
		{ unit_t::calc(drawing, args...) };
	};

	// A DrawUnit is just a struct with a static draw func that takes the Drawing&
	template <typename unit_t, typename... args_t>
	concept IsDrawUnit = requires(sdu::Drawing& drawing, args_t&&... args) {
		{ unit_t::draw(drawing, args...) } -> std::same_as<void>;
	};
}