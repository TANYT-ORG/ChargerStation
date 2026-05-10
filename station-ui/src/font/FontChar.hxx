/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <render/Mesh.hxx>

#include <glm/vec2.hpp>

#include <cstdint>
#include <memory>

namespace sui {
	struct FontRect {
		float minX = 0.0f;
		float minY = 0.0f;
		float maxX = 0.0f;
		float maxY = 0.0f;

		[[nodiscard]] constexpr float width() const {
			return maxX - minX;
		}

		[[nodiscard]] constexpr float height() const {
			return maxY - minY;
		}
	};

	struct FontChar {
		std::shared_ptr<ro::Mesh<ro::VertexBuffer<ro::FontVertex>>> mMesh{};

		uint32_t mCodepoint = 0;
		int32_t mGlyphIndex = 0;
		float mAdvance = 0.0f;
		FontRect mRect{};

		int32_t mCurveStart = 0;
		int32_t mCurveCount = 0;

		uint16_t mGlyphLocX = 0;
		uint16_t mGlyphLocY = 0;
		uint8_t mBandMaxX = 0;
		uint8_t mBandMaxY = 0;

		float mBandScaleX = 0.0f;
		float mBandScaleY = 0.0f;
		float mBandOffsetX = 0.0f;
		float mBandOffsetY = 0.0f;

		[[nodiscard]] constexpr bool drawable() const {
			return mCurveCount > 0 && static_cast<bool>(mMesh);
		}
	};
}
