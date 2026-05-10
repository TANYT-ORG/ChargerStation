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

	struct Circle {
		static void draw(Drawing& drawing, glm::vec2 center, float radius, Color color = Colors::WHITE);
	};
}