/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <font/FontManager.hxx>
#include <Color.hxx>

#include <glm/vec2.hpp>

#include <string_view>

namespace sdu {
	struct Drawing;

	using namespace sui;
	using namespace sui::ro;

	struct Text {
		static void draw(Drawing& drawing, const glm::vec2& position, std::string_view text, float size, Color color = Colors::WHITE, FontManager::Font font = FontManager::Font::Roboto);
		static void draw(Drawing& drawing, const glm::vec2& position, std::u16string_view text, float size, Color color = Colors::WHITE, FontManager::Font font = FontManager::Font::Roboto);
		static void flush(Drawing& drawing);
	};

	/*
	 *If I do this, implicit casts to std::string_view dont work...
	 *extern template void Text::draw<std::string_view>(sui::DrawContext& context, sui::DrawList& list, const glm::vec2& position, std::string_view text, float size, sui::Color color, sui::FontManager::Font font);
	extern template void Text::draw<std::u16string_view>(sui::DrawContext& context, sui::DrawList& list, const glm::vec2& position, std::u16string_view text, float size, sui::Color color, sui::FontManager::Font font);*/
}
