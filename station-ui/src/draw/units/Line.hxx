/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <Color.hxx>

#include <glm/vec2.hpp>

namespace sdu {
	struct Drawing;

	using namespace sui;

	struct Line {
		static void draw(Drawing& drawing, glm::vec2 start, glm::vec2 end, Color color = Colors::WHITE, float thickness = 3.0f);
	};
}