/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "FontChar.hxx"

#include <bgfx/bgfx.h>

#include <glm/vec2.hpp>

#include <stb_truetype.h>

#include <cstdint>
#include <optional>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace sui {
	struct ShapedGlyph {
		uint32_t mCodepoint = 0;
		int32_t mGlyphIndex = 0;
		float mAdvanceX = 0.0f;
		glm::vec2 mOffset{};
		uint32_t mCluster = 0;
	};

	struct TextGlyphPlacement {
		const FontChar* mGlyph = nullptr;
		glm::vec2 mOrigin{};
	};

	struct TextLayoutResult {
		std::vector<TextGlyphPlacement> mGlyphs{};
		glm::vec2 mSize{};
		float mBaselineOffset = 0.0f;
	};

	struct FontFace {
		struct Curve {
			float p1x = 0.0f;
			float p1y = 0.0f;
			float p2x = 0.0f;
			float p2y = 0.0f;
			float p3x = 0.0f;
			float p3y = 0.0f;
		};

		FontFace() = default;
		FontFace(const FontFace&) = delete;
		FontFace& operator=(const FontFace&) = delete;
		FontFace(FontFace&& other) noexcept;
		FontFace& operator=(FontFace&& other) noexcept;
		FontFace(float size, const std::vector<uint8_t>& fontData, uint32_t glyphRangeMin, uint32_t glyphRangeMax);
		~FontFace();

		void ensureGlyphs(std::string_view text);
		void ensureGlyphs(std::u16string_view text);

		[[nodiscard]] const FontChar* getChar(uint32_t codepoint) const;
		[[nodiscard]] TextLayoutResult layout(std::string_view text);
		[[nodiscard]] TextLayoutResult layout(std::u16string_view text);
		[[nodiscard]] float lineHeight() const;

		[[nodiscard]] bgfx::TextureHandle curveTexture() const { return mCurveTexture; }
		[[nodiscard]] bgfx::TextureHandle bandTexture() const { return mBandTexture; }

		uint32_t mGlyphRangeMin = 0;
		uint32_t mGlyphRangeMax = 128;

	private:
		struct CodepointItem {
			uint32_t mCodepoint = 0;
			bool mIsLineBreak = false;
		};

		void destroy();
		void ensureGlyph(uint32_t codepoint);
		void buildGlyph(uint32_t codepoint, int32_t glyphIndex);
		void uploadTextures();
		void rebuildGlyphMesh(FontChar& glyph);
		[[nodiscard]] TextLayoutResult layoutCodepoints(const std::vector<CodepointItem>& codepoints);
		[[nodiscard]] static std::vector<CodepointItem> decode(std::string_view text);
		[[nodiscard]] static std::vector<CodepointItem> decode(std::u16string_view text);

		std::vector<uint8_t> mFontData{};
		float mPixelSize = 0.0f;
		float mEmSize = 1.0f;
		float mLineHeight = 1.0f;
		float mAscent = 0.0f;
		float mDescent = 0.0f;

		struct stbtt_fontinfo mFontInfo{};
		std::vector<Curve> mCurves{};
		std::unordered_map<uint32_t, FontChar> mChars{};
		std::vector<uint32_t> mGlyphOrder{};

		bgfx::TextureHandle mCurveTexture = BGFX_INVALID_HANDLE;
		bgfx::TextureHandle mBandTexture = BGFX_INVALID_HANDLE;
	};
}
