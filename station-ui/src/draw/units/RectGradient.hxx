#pragma once

#include <Color.hxx>

#include <glm/vec2.hpp>

namespace sdu {
	struct Drawing;

	struct RectGradient {
		static void draw(Drawing& drawing, glm::vec2 min, glm::vec2 max, sui::Color color = sui::Colors::WHITE);
	};
}