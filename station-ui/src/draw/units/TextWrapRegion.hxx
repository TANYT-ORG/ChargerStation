/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Drawing.hxx"

#include <glm/vec2.hpp>

#include <string_view>

namespace sdu {
	using namespace sui;
	using namespace sui::ro;

	struct TextWrapRegion {
		static glm::vec2 calc(const Drawing& drawing, float maxWidth, std::string_view text, float fontSize);
	};
}