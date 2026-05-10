/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "FontManager.hxx"

#include <assets/IAssetLoader.hxx>
#include <App.hxx>

#include <util/assert.hxx>

#include "magic_enum/magic_enum.hpp"
#include "magic_enum/magic_enum_switch.hpp"

using namespace sui;

FontManager::FontManager(App& owner) : mOwner(owner) {
	// Always trigger a load to the default arial font
	[[maybe_unused]] auto& arial = getFontFace(Font::Roboto);
}
FontManager::~FontManager() {
	mFaces.clear();
}

FontFace& FontManager::getFontFace(Font font) {
	std::string_view path;
	switch (font) {
		case Font::FeatherIcon:
			path = "fonts/feathericon.ttf";
			break;
	case Font::Roboto:
		default:
			path = "fonts/Roboto.ttf";
			break;

	}
	uint32_t glyphRangeMin = 0;
	uint32_t glyphRangeMax = 0;
	magic_enum::enum_switch([&](auto value) {
		static constexpr Font f = value;
		using traits_t = FontTraits<f>;

		glyphRangeMin = traits_t::GLYPH_RANGE_MIN;
		glyphRangeMax = traits_t::GLYPH_RANGE_MAX;
	}, font);
	// ReSharper disable once CppTooWideScopeInitStatement
	const auto fontId = static_cast<size_t>(font);
	if (mFaces.size() < fontId + 1) {
		mFaces.resize(fontId + 1);
	}
	if (!mFaces[fontId].has_value()) {
		mFaces[fontId].emplace(GLYPH_FONT_SIZE, mOwner.getAssetLoader()->load(path, std::ios::binary), glyphRangeMin, glyphRangeMax);
	}
	ASSERT(not mFaces.empty(), "Not even the default font (arial) was loaded!");
	auto& fontOpt = mFaces.at(fontId);
	if (font == Font::Roboto) {
		ASSERT(fontOpt.has_value(), "Arial font should have been loaded by now");
	}
	// Return the font if we have it, otherwise return the first font (and hope at least the backup font was loaded lol)
	return fontOpt.has_value() ? fontOpt.value() : getFontFace(Font::Roboto);
}
