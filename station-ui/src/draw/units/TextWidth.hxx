/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Drawing.hxx"

#include <string_view>

namespace sdu {
	using namespace sui;

	struct TextWidth {
		static float calc(const Drawing& drawing, std::string_view text, float size);
	};
}