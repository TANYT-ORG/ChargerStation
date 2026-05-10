/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <string_view>

namespace sdu {
	struct Drawing;

	struct TextHeight {
		static float calc(const Drawing& drawing, std::string_view text, float size);
	};
}