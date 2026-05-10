/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Drawing.hxx"

#include <Color.hxx>

#include <glm/vec2.hpp>

namespace sdu {
	using namespace sui;
	using namespace sui::ro;

	struct Rect {
		static void draw(Drawing& drawing, glm::vec2 min, glm::vec2 max, Color color = Colors::WHITE);
	};
}