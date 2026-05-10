/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "TextSize.hxx"

#include <App.hxx>
#include <font/FontManager.hxx>

using namespace sui;
using namespace sdu;

glm::vec2 TextSize::calc(const Drawing& drawing, const std::string_view text, const float size, const FontManager::Font efont) {
	auto& fontManager = App::inst().get<FontManager>();
	auto& font = fontManager.getFontFace(efont);
	return font.layout(text).mSize * size;
}

glm::vec2 TextSize::calc(const Drawing& drawing, const std::u16string_view text, const float size, const FontManager::Font efont) {
	auto& fontManager = App::inst().get<FontManager>();
	auto& font = fontManager.getFontFace(efont);
	return font.layout(text).mSize * size;
}
