/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "FontFace.hxx"

#include <optional>
#include <vector>

namespace sui {
	struct IAssetLoader;

	struct FontManager {
		enum struct Font {
			Roboto,
			FeatherIcon
		};
		static constexpr float GLYPH_FONT_SIZE = 96.0f;

		explicit FontManager(struct App& owner);
		~FontManager();

		FontFace& getFontFace(Font font);
	private:
		std::vector<std::optional<FontFace>> mFaces{};
        App& mOwner;
	};

	template<FontManager::Font font>
	struct FontTraits {
		static constexpr uint32_t GLYPH_RANGE_MIN = 0;
		static constexpr uint32_t GLYPH_RANGE_MAX = 128;
	};
	template<>
	struct FontTraits<FontManager::Font::FeatherIcon> {
		static constexpr uint32_t GLYPH_RANGE_MIN = 0xF100;
		static constexpr uint32_t GLYPH_RANGE_MAX = 0xF20A;
	};
}
