/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "FontFace.hxx"

#include <render/Vertex.hxx>
#include <util/assert.hxx>

#include <bx/bx.h>
#include <bx/sort.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>

using namespace sui;

namespace {
	static constexpr uint16_t kSlugTextureWidth = 4096;
	static constexpr uint8_t kMaxBands = 8;

	struct CurveRef {
		int32_t mIndex = 0;
		float mSortKey = 0.0f;
	};

	struct BandEntry {
		uint32_t mCount = 0;
		uint32_t mOffset = 0;
	};

	struct GlyphBandData {
		std::array<BandEntry, kMaxBands> mHBands{};
		std::array<BandEntry, kMaxBands> mVBands{};
		uint8_t mNumHBands = 1;
		uint8_t mNumVBands = 1;
		std::vector<uint32_t> mCurveLocList{};
	};

	[[nodiscard]] int32_t compareCurveRefDescending(const void* lhs, const void* rhs) {
		const auto lk = static_cast<const CurveRef*>(lhs)->mSortKey;
		const auto rk = static_cast<const CurveRef*>(rhs)->mSortKey;
		return (lk > rk) ? -1 : (lk < rk) ? 1 : 0;
	}

	void collectHBand(
		const std::vector<FontFace::Curve>& curves,
		int32_t start,
		int32_t count,
		float bandMinY,
		float bandMaxY,
		std::vector<int32_t>& outResult
	) {
		std::vector<CurveRef> refs;
		refs.reserve(static_cast<size_t>(count));

		for (int32_t ii = 0; ii < count; ++ii) {
			const auto& curve = curves[static_cast<size_t>(start + ii)];
			const float curveMinY = std::min({curve.p1y, curve.p2y, curve.p3y});
			const float curveMaxY = std::max({curve.p1y, curve.p2y, curve.p3y});
			if (curveMaxY < bandMinY || curveMinY > bandMaxY) {
				continue;
			}

			refs.push_back({start + ii, std::max({curve.p1x, curve.p2x, curve.p3x})});
		}

		if (!refs.empty()) {
			bx::quickSort(refs.data(), static_cast<uint32_t>(refs.size()), compareCurveRefDescending);
		}

		for (const auto& ref : refs) {
			outResult.push_back(ref.mIndex);
		}
	}

	void collectVBand(
		const std::vector<FontFace::Curve>& curves,
		int32_t start,
		int32_t count,
		float bandMinX,
		float bandMaxX,
		std::vector<int32_t>& outResult
	) {
		std::vector<CurveRef> refs;
		refs.reserve(static_cast<size_t>(count));

		for (int32_t ii = 0; ii < count; ++ii) {
			const auto& curve = curves[static_cast<size_t>(start + ii)];
			const float curveMinX = std::min({curve.p1x, curve.p2x, curve.p3x});
			const float curveMaxX = std::max({curve.p1x, curve.p2x, curve.p3x});
			if (curveMaxX < bandMinX || curveMinX > bandMaxX) {
				continue;
			}

			refs.push_back({start + ii, std::max({curve.p1y, curve.p2y, curve.p3y})});
		}

		if (!refs.empty()) {
			bx::quickSort(refs.data(), static_cast<uint32_t>(refs.size()), compareCurveRefDescending);
		}

		for (const auto& ref : refs) {
			outResult.push_back(ref.mIndex);
		}
	}

}

FontFace::FontFace(FontFace&& other) noexcept {
	*this = std::move(other);
}

FontFace& FontFace::operator=(FontFace&& other) noexcept {
	if (this == &other) {
		return *this;
	}

	destroy();

	mFontData = std::move(other.mFontData);
	mPixelSize = other.mPixelSize;
	mEmSize = other.mEmSize;
	mLineHeight = other.mLineHeight;
	mAscent = other.mAscent;
	mDescent = other.mDescent;
	mFontInfo = other.mFontInfo;
	mCurves = std::move(other.mCurves);
	mChars = std::move(other.mChars);
	mGlyphOrder = std::move(other.mGlyphOrder);
	mCurveTexture = other.mCurveTexture;
	mBandTexture = other.mBandTexture;
	mGlyphRangeMin = other.mGlyphRangeMin;
	mGlyphRangeMax = other.mGlyphRangeMax;

	other.mCurveTexture = BGFX_INVALID_HANDLE;
	other.mBandTexture = BGFX_INVALID_HANDLE;
	std::memset(&other.mFontInfo, 0, sizeof(other.mFontInfo));

	return *this;
}

FontFace::FontFace(const float size, const std::vector<uint8_t>& fontData, const uint32_t glyphRangeMin, const uint32_t glyphRangeMax)
	: mFontData(fontData),
	  mPixelSize(size),
	  mGlyphRangeMin(glyphRangeMin),
	  mGlyphRangeMax(glyphRangeMax) {
	ASSERT(stbtt_InitFont(&mFontInfo, mFontData.data(), stbtt_GetFontOffsetForIndex(mFontData.data(), 0)) != 0);

	const float scale1px = stbtt_ScaleForMappingEmToPixels(&mFontInfo, 1.0f);
	mEmSize = 1.0f / scale1px;

	int32_t ascent = 0;
	int32_t descent = 0;
	int32_t lineGap = 0;
	stbtt_GetFontVMetrics(&mFontInfo, &ascent, &descent, &lineGap);
	mAscent = static_cast<float>(ascent) / mEmSize;
	mDescent = static_cast<float>(descent) / mEmSize;
	mLineHeight = static_cast<float>(ascent - descent + lineGap) / mEmSize;

	buildGlyph(0, 0);
	for (uint32_t codepoint = mGlyphRangeMin; codepoint < mGlyphRangeMax; ++codepoint) {
		ensureGlyph(codepoint);
	}

	uploadTextures();
}

FontFace::~FontFace() {
	destroy();
}

void FontFace::destroy() {
	if (bgfx::isValid(mCurveTexture)) {
		bgfx::destroy(mCurveTexture);
		mCurveTexture = BGFX_INVALID_HANDLE;
	}
	if (bgfx::isValid(mBandTexture)) {
		bgfx::destroy(mBandTexture);
		mBandTexture = BGFX_INVALID_HANDLE;
	}
}

float FontFace::lineHeight() const {
	return mLineHeight;
}

const FontChar* FontFace::getChar(const uint32_t codepoint) const {
	if (const auto it = mChars.find(codepoint); it != mChars.end()) {
		return &it->second;
	}
	if (const auto fallback = mChars.find(0); fallback != mChars.end()) {
		return &fallback->second;
	}
	return nullptr;
}

void FontFace::ensureGlyph(const uint32_t codepoint) {
	if (mChars.contains(codepoint)) {
		return;
	}

	const int32_t glyphIndex = stbtt_FindGlyphIndex(&mFontInfo, static_cast<int32_t>(codepoint));
	buildGlyph(codepoint, glyphIndex);
}

void FontFace::ensureGlyphs(const std::string_view text) {
	const auto codepoints = decode(text);
	bool changed = false;
	for (const auto& item : codepoints) {
		if (item.mIsLineBreak || mChars.contains(item.mCodepoint)) {
			continue;
		}

		const auto before = mChars.size();
		ensureGlyph(item.mCodepoint);
		changed |= mChars.size() != before;
	}

	if (changed) {
		uploadTextures();
	}
}

void FontFace::ensureGlyphs(const std::u16string_view text) {
	const auto codepoints = decode(text);
	bool changed = false;
	for (const auto& item : codepoints) {
		if (item.mIsLineBreak || mChars.contains(item.mCodepoint)) {
			continue;
		}

		const auto before = mChars.size();
		ensureGlyph(item.mCodepoint);
		changed |= mChars.size() != before;
	}

	if (changed) {
		uploadTextures();
	}
}

void FontFace::buildGlyph(const uint32_t codepoint, const int32_t glyphIndex) {
	FontChar glyph{};
	glyph.mCodepoint = codepoint;
	glyph.mGlyphIndex = glyphIndex;
	glyph.mCurveStart = static_cast<int32_t>(mCurves.size());

	stbtt_vertex* vertices = nullptr;
	const int32_t numVertices = stbtt_GetGlyphShape(&mFontInfo, glyphIndex, &vertices);
	if (numVertices > 0) {
		float cx = 0.0f;
		float cy = 0.0f;
		for (int32_t ii = 0; ii < numVertices; ++ii) {
			const auto& v = vertices[ii];
			switch (v.type) {
			case STBTT_vmove:
				cx = static_cast<float>(v.x) / mEmSize;
				cy = static_cast<float>(v.y) / mEmSize;
				break;
			case STBTT_vline: {
				Curve c{};
				c.p1x = cx;
				c.p1y = cy;
				c.p3x = static_cast<float>(v.x) / mEmSize;
				c.p3y = static_cast<float>(v.y) / mEmSize;
				c.p2x = 0.5f * (c.p1x + c.p3x);
				c.p2y = 0.5f * (c.p1y + c.p3y);
				mCurves.push_back(c);

				cx = c.p3x;
				cy = c.p3y;
				break;
			}
			case STBTT_vcurve: {
				Curve c{};
				c.p1x = cx;
				c.p1y = cy;
				c.p2x = static_cast<float>(v.cx) / mEmSize;
				c.p2y = static_cast<float>(v.cy) / mEmSize;
				c.p3x = static_cast<float>(v.x) / mEmSize;
				c.p3y = static_cast<float>(v.y) / mEmSize;
				mCurves.push_back(c);

				cx = c.p3x;
				cy = c.p3y;
				break;
			}
			case STBTT_vcubic: {
				const float b1x = static_cast<float>(v.cx) / mEmSize;
				const float b1y = static_cast<float>(v.cy) / mEmSize;
				const float b2x = static_cast<float>(v.cx1) / mEmSize;
				const float b2y = static_cast<float>(v.cy1) / mEmSize;
				const float b3x = static_cast<float>(v.x) / mEmSize;
				const float b3y = static_cast<float>(v.y) / mEmSize;

				const float c0x = cx + (b1x - cx) * 0.75f;
				const float c0y = cy + (b1y - cy) * 0.75f;
				const float c1x = b3x + (b2x - b3x) * 0.75f;
				const float c1y = b3y + (b2y - b3y) * 0.75f;
				const float dx = 0.5f * (c0x + c1x);
				const float dy = 0.5f * (c0y + c1y);

				mCurves.push_back({cx, cy, c0x, c0y, dx, dy});
				mCurves.push_back({dx, dy, c1x, c1y, b3x, b3y});

				cx = b3x;
				cy = b3y;
				break;
			}
			default:
				break;
			}
		}

		stbtt_FreeShape(&mFontInfo, vertices);
	}

	glyph.mCurveCount = static_cast<int32_t>(mCurves.size()) - glyph.mCurveStart;

	int32_t advanceWidth = 0;
	int32_t leftSideBearing = 0;
	stbtt_GetGlyphHMetrics(&mFontInfo, glyphIndex, &advanceWidth, &leftSideBearing);
	glyph.mAdvance = static_cast<float>(advanceWidth) / mEmSize;

	int32_t x0 = 0;
	int32_t y0 = 0;
	int32_t x1 = 0;
	int32_t y1 = 0;
	if (stbtt_GetGlyphBox(&mFontInfo, glyphIndex, &x0, &y0, &x1, &y1) != 0) {
		glyph.mRect.minX = static_cast<float>(x0) / mEmSize;
		glyph.mRect.minY = static_cast<float>(y0) / mEmSize;
		glyph.mRect.maxX = static_cast<float>(x1) / mEmSize;
		glyph.mRect.maxY = static_cast<float>(y1) / mEmSize;
	}

	mGlyphOrder.push_back(codepoint);
	mChars.emplace(codepoint, std::move(glyph));
}

void FontFace::rebuildGlyphMesh(FontChar& glyph) {
	if (glyph.mCurveCount <= 0) {
		glyph.mMesh.reset();
		return;
	}

	const glm::vec4 glyphData{
		static_cast<float>(glyph.mGlyphLocX),
		static_cast<float>(glyph.mGlyphLocY),
		static_cast<float>(glyph.mBandMaxX),
		static_cast<float>(glyph.mBandMaxY)
	};

	const float x0 = glyph.mRect.minX;
	const float y0 = glyph.mRect.minY;
	const float x1 = glyph.mRect.maxX;
	const float y1 = glyph.mRect.maxY;
	constexpr float normal = 1.0f;

	const std::array<ro::FontVertex, 4> vertices = {
		ro::FontVertex{
			glm::vec4{x0, y0, -normal, -normal},
			glm::vec4{x0, y0, 0.0f, 0.0f},
			glm::vec4{glyph.mBandScaleX, glyph.mBandScaleY, glyph.mBandOffsetX, glyph.mBandOffsetY},
			glyphData
		},
		ro::FontVertex{
			glm::vec4{x1, y0, normal, -normal},
			glm::vec4{x1, y0, 0.0f, 0.0f},
			glm::vec4{glyph.mBandScaleX, glyph.mBandScaleY, glyph.mBandOffsetX, glyph.mBandOffsetY},
			glyphData
		},
		ro::FontVertex{
			glm::vec4{x0, y1, -normal, normal},
			glm::vec4{x0, y1, 0.0f, 0.0f},
			glm::vec4{glyph.mBandScaleX, glyph.mBandScaleY, glyph.mBandOffsetX, glyph.mBandOffsetY},
			glyphData
		},
		ro::FontVertex{
			glm::vec4{x1, y1, normal, normal},
			glm::vec4{x1, y1, 0.0f, 0.0f},
			glm::vec4{glyph.mBandScaleX, glyph.mBandScaleY, glyph.mBandOffsetX, glyph.mBandOffsetY},
			glyphData
		},
	};

	glyph.mMesh = std::make_shared<ro::Mesh<ro::VertexBuffer<ro::FontVertex>>>(std::span<const ro::FontVertex>(vertices));
}

void FontFace::uploadTextures() {
	const auto numCurves = static_cast<uint32_t>(mCurves.size());
	std::vector<uint32_t> curveTexelIndex(numCurves);
	uint32_t curveTexels = 0;

	for (uint32_t ii = 0; ii < numCurves; ++ii) {
		const auto row0 = curveTexels / kSlugTextureWidth;
		const auto row1 = (curveTexels + 1) / kSlugTextureWidth;
		if (row0 != row1) {
			curveTexels = row1 * kSlugTextureWidth;
		}

		curveTexelIndex[ii] = curveTexels;
		curveTexels += 2;
	}

	uint16_t curveTexHeight = static_cast<uint16_t>((curveTexels + kSlugTextureWidth - 1) / kSlugTextureWidth);
	curveTexHeight = std::max<uint16_t>(curveTexHeight, 1);

	std::vector<GlyphBandData> allGlyphBands;
	allGlyphBands.reserve(mGlyphOrder.size());

	uint32_t bandTexRow = 0;
	for (const auto codepoint : mGlyphOrder) {
		auto& glyph = mChars.at(codepoint);
		GlyphBandData bandData{};

		if (glyph.mCurveCount <= 0) {
			glyph.mGlyphLocX = 0;
			glyph.mGlyphLocY = static_cast<uint16_t>(bandTexRow);
			allGlyphBands.push_back(std::move(bandData));
			++bandTexRow;
			continue;
		}

		const float bbWidth = glyph.mRect.width();
		const float bbHeight = glyph.mRect.height();
		const uint8_t numHBands = std::clamp<uint8_t>(static_cast<uint8_t>(glyph.mCurveCount / 2), 1, kMaxBands);
		const uint8_t numVBands = std::clamp<uint8_t>(static_cast<uint8_t>(glyph.mCurveCount / 2), 1, kMaxBands);

		glyph.mGlyphLocX = 0;
		glyph.mGlyphLocY = static_cast<uint16_t>(bandTexRow);
		glyph.mBandMaxX = static_cast<uint8_t>(numVBands - 1);
		glyph.mBandMaxY = static_cast<uint8_t>(numHBands - 1);
		glyph.mBandScaleX = (bbWidth > 0.0f) ? static_cast<float>(numVBands) / bbWidth : 0.0f;
		glyph.mBandScaleY = (bbHeight > 0.0f) ? static_cast<float>(numHBands) / bbHeight : 0.0f;
		glyph.mBandOffsetX = -glyph.mRect.minX * glyph.mBandScaleX;
		glyph.mBandOffsetY = -glyph.mRect.minY * glyph.mBandScaleY;

		bandData.mNumHBands = numHBands;
		bandData.mNumVBands = numVBands;

		const float bandHeight = bbHeight / static_cast<float>(numHBands);
		for (uint8_t bb = 0; bb < numHBands; ++bb) {
			const float bandMinY = glyph.mRect.minY + static_cast<float>(bb) * bandHeight;
			const float bandMaxY = glyph.mRect.minY + static_cast<float>(bb + 1) * bandHeight;
			std::vector<int32_t> curvesInBand;
			collectHBand(mCurves, glyph.mCurveStart, glyph.mCurveCount, bandMinY, bandMaxY, curvesInBand);

			auto& entry = bandData.mHBands[bb];
			entry.mCount = static_cast<uint32_t>(curvesInBand.size());
			entry.mOffset = static_cast<uint32_t>(bandData.mCurveLocList.size());
			for (const auto curveIndex : curvesInBand) {
				const auto texelIndex = curveTexelIndex[static_cast<size_t>(curveIndex)];
				bandData.mCurveLocList.push_back(texelIndex % kSlugTextureWidth);
				bandData.mCurveLocList.push_back(texelIndex / kSlugTextureWidth);
			}
		}

		const float bandWidth = bbWidth / static_cast<float>(numVBands);
		for (uint8_t bb = 0; bb < numVBands; ++bb) {
			const float bandMinX = glyph.mRect.minX + static_cast<float>(bb) * bandWidth;
			const float bandMaxX = glyph.mRect.minX + static_cast<float>(bb + 1) * bandWidth;
			std::vector<int32_t> curvesInBand;
			collectVBand(mCurves, glyph.mCurveStart, glyph.mCurveCount, bandMinX, bandMaxX, curvesInBand);

			auto& entry = bandData.mVBands[bb];
			entry.mCount = static_cast<uint32_t>(curvesInBand.size());
			entry.mOffset = static_cast<uint32_t>(bandData.mCurveLocList.size());
			for (const auto curveIndex : curvesInBand) {
				const auto texelIndex = curveTexelIndex[static_cast<size_t>(curveIndex)];
				bandData.mCurveLocList.push_back(texelIndex % kSlugTextureWidth);
				bandData.mCurveLocList.push_back(texelIndex / kSlugTextureWidth);
			}
		}

		const uint32_t headerSize = static_cast<uint32_t>(numHBands + numVBands);
		for (uint8_t bb = 0; bb < numHBands; ++bb) {
			bandData.mHBands[bb].mOffset = headerSize + bandData.mHBands[bb].mOffset / 2;
		}
		for (uint8_t bb = 0; bb < numVBands; ++bb) {
			bandData.mVBands[bb].mOffset = headerSize + bandData.mVBands[bb].mOffset / 2;
		}

		allGlyphBands.push_back(std::move(bandData));
		++bandTexRow;
	}

	if (bgfx::isValid(mCurveTexture)) {
		bgfx::destroy(mCurveTexture);
	}
	{
		const auto* mem = bgfx::alloc(kSlugTextureWidth * curveTexHeight * 4 * sizeof(float));
		bx::memSet(mem->data, 0, mem->size);
		auto* dst = reinterpret_cast<float*>(mem->data);

		for (uint32_t ii = 0; ii < numCurves; ++ii) {
			const auto& curve = mCurves[ii];
			const auto texelIndex = curveTexelIndex[ii];

			auto off0 = texelIndex * 4;
			dst[off0 + 0] = curve.p1x;
			dst[off0 + 1] = curve.p1y;
			dst[off0 + 2] = curve.p2x;
			dst[off0 + 3] = curve.p2y;

			auto off1 = (texelIndex + 1) * 4;
			dst[off1 + 0] = curve.p3x;
			dst[off1 + 1] = curve.p3y;
		}

		mCurveTexture = bgfx::createTexture2D(
			kSlugTextureWidth,
			curveTexHeight,
			false,
			1,
			bgfx::TextureFormat::RGBA32F,
			BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP,
			mem
		);
	}

	if (bgfx::isValid(mBandTexture)) {
		bgfx::destroy(mBandTexture);
	}
	{
		const auto bandTexHeight = static_cast<uint16_t>(std::max<uint32_t>(bandTexRow, 1));
		const auto* mem = bgfx::alloc(kSlugTextureWidth * bandTexHeight * 4 * sizeof(float));
		bx::memSet(mem->data, 0, mem->size);
		auto* dst = reinterpret_cast<float*>(mem->data);

		for (size_t glyphIndex = 0; glyphIndex < mGlyphOrder.size(); ++glyphIndex) {
			auto& glyph = mChars.at(mGlyphOrder[glyphIndex]);
			auto& bandData = allGlyphBands[glyphIndex];

			const uint32_t rowBase = static_cast<uint32_t>(glyph.mGlyphLocY) * kSlugTextureWidth;
			const auto numHBands = bandData.mNumHBands;
			const auto numVBands = bandData.mNumVBands;
			const auto headerSize = static_cast<uint32_t>(numHBands + numVBands);
			const auto numLocPairs = static_cast<uint32_t>(bandData.mCurveLocList.size() / 2);
			ASSERT(headerSize + numLocPairs < kSlugTextureWidth, "Slug band row overflowed the fixed texture width");

			for (uint8_t bb = 0; bb < numHBands; ++bb) {
				const auto col = static_cast<uint32_t>(glyph.mGlyphLocX + bb);
				const auto off = (rowBase + col) * 4;
				dst[off + 0] = static_cast<float>(bandData.mHBands[bb].mCount);
				dst[off + 1] = static_cast<float>(bandData.mHBands[bb].mOffset);
			}

			for (uint8_t bb = 0; bb < numVBands; ++bb) {
				const auto col = static_cast<uint32_t>(glyph.mGlyphLocX + numHBands + bb);
				const auto off = (rowBase + col) * 4;
				dst[off + 0] = static_cast<float>(bandData.mVBands[bb].mCount);
				dst[off + 1] = static_cast<float>(bandData.mVBands[bb].mOffset);
			}

			for (uint32_t ll = 0; ll < numLocPairs; ++ll) {
				const auto col = static_cast<uint32_t>(glyph.mGlyphLocX) + headerSize + ll;
				const auto off = (rowBase + col) * 4;
				dst[off + 0] = static_cast<float>(bandData.mCurveLocList[ll * 2 + 0]);
				dst[off + 1] = static_cast<float>(bandData.mCurveLocList[ll * 2 + 1]);
			}

			rebuildGlyphMesh(glyph);
		}

		mBandTexture = bgfx::createTexture2D(
			kSlugTextureWidth,
			bandTexHeight,
			false,
			1,
			bgfx::TextureFormat::RGBA32F,
			BGFX_SAMPLER_POINT | BGFX_SAMPLER_UVW_CLAMP,
			mem
		);
	}
}

std::vector<FontFace::CodepointItem> FontFace::decode(const std::string_view text) {
	std::vector<CodepointItem> result;
	result.reserve(text.size());

	size_t ii = 0;
	while (ii < text.size()) {
		const auto ch = static_cast<uint8_t>(text[ii]);
		if (ch == '\n') {
			result.push_back({0, true});
			++ii;
			continue;
		}
		if (ch == '\r') {
			++ii;
			continue;
		}

		uint32_t codepoint = 0;
		size_t length = 0;
		if ((ch & 0x80u) == 0) {
			codepoint = ch;
			length = 1;
		} else if ((ch & 0xE0u) == 0xC0u && ii + 1 < text.size()) {
			codepoint = ((ch & 0x1Fu) << 6u) | (static_cast<uint8_t>(text[ii + 1]) & 0x3Fu);
			length = 2;
		} else if ((ch & 0xF0u) == 0xE0u && ii + 2 < text.size()) {
			codepoint = ((ch & 0x0Fu) << 12u)
				| ((static_cast<uint8_t>(text[ii + 1]) & 0x3Fu) << 6u)
				| (static_cast<uint8_t>(text[ii + 2]) & 0x3Fu);
			length = 3;
		} else if ((ch & 0xF8u) == 0xF0u && ii + 3 < text.size()) {
			codepoint = ((ch & 0x07u) << 18u)
				| ((static_cast<uint8_t>(text[ii + 1]) & 0x3Fu) << 12u)
				| ((static_cast<uint8_t>(text[ii + 2]) & 0x3Fu) << 6u)
				| (static_cast<uint8_t>(text[ii + 3]) & 0x3Fu);
			length = 4;
		} else {
			codepoint = 0xfffd;
			length = 1;
		}

		result.push_back({codepoint, false});
		ii += length;
	}

	return result;
}

std::vector<FontFace::CodepointItem> FontFace::decode(const std::u16string_view text) {
	std::vector<CodepointItem> result;
	result.reserve(text.size());

	for (size_t ii = 0; ii < text.size(); ++ii) {
		const auto ch = text[ii];
		if (ch == u'\n') {
			result.push_back({0, true});
			continue;
		}
		if (ch == u'\r') {
			continue;
		}

		uint32_t codepoint = ch;
		if (0xD800u <= ch && ch <= 0xDBFFu && ii + 1 < text.size()) {
			const auto lo = text[ii + 1];
			if (0xDC00u <= lo && lo <= 0xDFFFu) {
				codepoint = 0x10000u + (((static_cast<uint32_t>(ch) - 0xD800u) << 10u) | (static_cast<uint32_t>(lo) - 0xDC00u));
				++ii;
			}
		}

		result.push_back({codepoint, false});
	}

	return result;
}

TextLayoutResult FontFace::layout(std::string_view text) {
	ensureGlyphs(text);
	return layoutCodepoints(decode(text));
}

TextLayoutResult FontFace::layout(std::u16string_view text) {
	ensureGlyphs(text);
	return layoutCodepoints(decode(text));
}

TextLayoutResult FontFace::layoutCodepoints(const std::vector<CodepointItem>& codepoints) {
	TextLayoutResult result{};

	float penX = 0.0f;
	float penY = 0.0f;
	float maxWidth = 0.0f;
	int32_t previousGlyph = 0;
	uint32_t lineCount = 1;

	for (size_t ii = 0; ii <= codepoints.size(); ++ii) {
		const bool atEnd = ii == codepoints.size();
		const bool lineBreak = !atEnd && codepoints[ii].mIsLineBreak;

		if (atEnd || lineBreak) {
			maxWidth = std::max(maxWidth, penX);

			if (!atEnd) {
				penX = 0.0f;
				penY += mLineHeight;
				previousGlyph = 0;
				++lineCount;
			}
			continue;
		}

		const auto* glyph = getChar(codepoints[ii].mCodepoint);
		if (glyph == nullptr) {
			continue;
		}

		if (previousGlyph != 0 && glyph->mGlyphIndex != 0) {
			penX += static_cast<float>(stbtt_GetGlyphKernAdvance(&mFontInfo, previousGlyph, glyph->mGlyphIndex)) / mEmSize;
		}

		if (glyph->drawable()) {
			result.mGlyphs.push_back({
				glyph,
				{
					penX,
					penY
				}
			});
		}

		penX += glyph->mAdvance;
		previousGlyph = glyph->mGlyphIndex;
	}

	const float totalHeight = codepoints.empty()
		? 0.0f
		: static_cast<float>(lineCount) * mLineHeight;
	result.mSize = {maxWidth, totalHeight};
	result.mBaselineOffset = codepoints.empty() ? 0.0f : mAscent;
	return result;
}
