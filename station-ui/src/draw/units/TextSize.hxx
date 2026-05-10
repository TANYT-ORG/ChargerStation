/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <font/FontManager.hxx>

#include <glm/vec2.hpp>

#include <string_view>

namespace sdu {
	struct Drawing;

	using namespace sui;

	struct TextSize {
		static glm::vec2 calc(const Drawing& drawing, std::string_view text, float size, FontManager::Font font = FontManager::Font::Roboto);
		static glm::vec2 calc(const Drawing& drawing, std::u16string_view text, float size, FontManager::Font font = FontManager::Font::Roboto);
	};
}