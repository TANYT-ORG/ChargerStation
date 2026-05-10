/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <ui/Alignment.hxx>
#include <Color.hxx>

#include <glm/vec2.hpp>

#include <string_view>

namespace sdu {
	struct Drawing;

	using namespace sui;

	struct TextWrapped {
		static void draw(Drawing& drawing, std::string_view text, float size, const glm::vec2& position, float maxWidth, AlignmentX alignX, AlignmentY alignY, Color color = Colors::WHITE);
	};
}