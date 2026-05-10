/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Text.hxx"

#include "Drawing.hxx"

#include <App.hxx>
#include <font/FontChar.hxx>
#include <render/TransientIndexBuffer.hxx>
#include <render/TransientVertexBuffer.hxx>
#include <render/Renderer.hxx>

#include <cmath>
#include <glm/mat2x2.hpp>
#include <cstdint>
#include <limits>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace sui;
using namespace sdu;

namespace {
	[[nodiscard]] glm::vec2 slugEmsPerPixel(const ro::Transform& transform, const float size) {
		const auto& matrix = transform.getMatrix();
		const glm::mat2 localToScreen{
			glm::vec2{matrix[0][0], matrix[0][1]},
			glm::vec2{matrix[1][0], matrix[1][1]}
		};

		const float det = glm::determinant(localToScreen);
		if (std::abs(det) <= 1.0e-6f) {
			const float fallback = size > 0.0f ? 1.0f / size : 0.0f;
			return {fallback, fallback};
		}

		const glm::mat2 screenToLocal = glm::inverse(localToScreen);
		return {
			std::abs(screenToLocal[0][0]) + std::abs(screenToLocal[1][0]),
			std::abs(screenToLocal[0][1]) + std::abs(screenToLocal[1][1])
		};
	}

	template<typename text_t>
	void drawTextFallback(Drawing& drawing, const ro::Transform& baseTransform, const glm::vec2& position, const text_t text, const float size, const Color color, const FontManager::Font efont) {
		auto& resources = drawing.mRenderer.resources();
		auto& fontManager = App::inst().get<FontManager>();
		auto& font = fontManager.getFontFace(efont);
		const auto layout = font.layout(text);

		for (const auto& placement : layout.mGlyphs) {
			if (placement.mGlyph == nullptr || !placement.mGlyph->drawable()) {
				continue;
			}

			Transform transform;
			transform.translate({
				position + glm::vec2{0.0f, layout.mBaselineOffset * size} + placement.mOrigin * size,
				0.0f
			});
			transform.scale({size, -size, 1.0f});
			const auto finalTransform = baseTransform.transform(transform);

			auto curveTexture = font.curveTexture();
			auto bandTexture = font.bandTexture();
			auto params = glm::vec4{slugEmsPerPixel(finalTransform, size), 0.0f, 0.0f};
			auto mesh = placement.mGlyph->mMesh;

			drawing.draw<ro::RenderItem>(
				finalTransform,
				[mesh]() {
					if (mesh) {
						mesh->bind();
					}
				},
				[curveTexture, bandTexture, params](Renderer& renderer) {
					auto& renderResources = renderer.resources();
					bgfx::setTexture(0, renderResources.get<"s_curveData">().handle(), curveTexture);
					bgfx::setTexture(1, renderResources.get<"s_bandData">().handle(), bandTexture);
					renderResources.get<"u_params">().setVec4(params);
				},
				resources.get<"font">().handle(),
				glm::vec4{color},
				ro::Sampler{},
				ro::Sampler{}
			);
		}
	}

	template<typename text_t>
	void drawTextNow(Drawing& drawing, const ro::Transform& baseTransform, const glm::vec2& position, const text_t text, const float size, const Color color, const FontManager::Font efont) {
		auto& resources = drawing.mRenderer.resources();
		auto& fontManager = App::inst().get<FontManager>();
		auto& font = fontManager.getFontFace(efont);
		const auto layout = font.layout(text);

		std::vector<FontVertex> vertices{};
		std::vector<IndexBuffer::index_type> indices{};
		vertices.reserve(layout.mGlyphs.size() * 4);
		indices.reserve(layout.mGlyphs.size() * 6);
		bool firstGlyph = true;

		for (const auto& placement : layout.mGlyphs) {
			if (placement.mGlyph == nullptr || !placement.mGlyph->drawable()) {
				continue;
			}

			const auto& glyph = *placement.mGlyph;
			const float x0 = placement.mOrigin.x + glyph.mRect.minX;
			const float y0 = placement.mOrigin.y + glyph.mRect.minY;
			const float x1 = placement.mOrigin.x + glyph.mRect.maxX;
			const float y1 = placement.mOrigin.y + glyph.mRect.maxY;
			constexpr float normal = 1.0f;

			const glm::vec4 glyphData{
				static_cast<float>(glyph.mGlyphLocX),
				static_cast<float>(glyph.mGlyphLocY),
				static_cast<float>(glyph.mBandMaxX),
				static_cast<float>(glyph.mBandMaxY)
			};
			const glm::vec4 banding{
				glyph.mBandScaleX,
				glyph.mBandScaleY,
				glyph.mBandOffsetX,
				glyph.mBandOffsetY
			};

			const auto base = static_cast<uint32_t>(vertices.size());
			vertices.emplace_back(
				glm::vec4{x0, y0, -normal, -normal},
				glm::vec4{glyph.mRect.minX, glyph.mRect.minY, 0.0f, 0.0f},
				banding,
				glyphData);

			vertices.emplace_back(
				glm::vec4{x1, y0, normal, -normal},
				glm::vec4{glyph.mRect.maxX, glyph.mRect.minY, 0.0f, 0.0f},
				banding,
				glyphData);

			vertices.emplace_back(
				glm::vec4{x0, y1, -normal, normal},
				glm::vec4{glyph.mRect.minX, glyph.mRect.maxY, 0.0f, 0.0f},
				banding,
				glyphData);

			vertices.emplace_back(
				glm::vec4{x1, y1, normal, normal},
				glm::vec4{glyph.mRect.maxX, glyph.mRect.maxY, 0.0f, 0.0f},
				banding,
				glyphData);

			if (!firstGlyph) {
				// Bridge separate quads in the strip with degenerate triangles.
				indices.emplace_back(static_cast<IndexBuffer::index_type>(base - 1));
				indices.emplace_back(static_cast<IndexBuffer::index_type>(base + 0));
			}

			indices.emplace_back(static_cast<IndexBuffer::index_type>(base + 0));
			indices.emplace_back(static_cast<IndexBuffer::index_type>(base + 1));
			indices.emplace_back(static_cast<IndexBuffer::index_type>(base + 2));
			indices.emplace_back(static_cast<IndexBuffer::index_type>(base + 3));
			firstGlyph = false;
		}

		if (vertices.empty()) {
			return;
		}

		if (vertices.size() > std::numeric_limits<ro::IndexBuffer::index_type>::max()
		 || bgfx::getAvailTransientVertexBuffer(static_cast<uint32_t>(vertices.size()), ro::FontVertex::mLayout) < vertices.size()
		 || bgfx::getAvailTransientIndexBuffer(static_cast<uint32_t>(indices.size())) < indices.size()) {
			drawTextFallback(drawing, baseTransform, position, text, size, color, efont);
			return;
		}

		Transform transform;
		transform.translate({
			position + glm::vec2{0.0f, layout.mBaselineOffset * size},
			0.0f
		});
		transform.scale({size, -size, 1.0f});
		const auto finalTransform = baseTransform.transform(transform);

		auto curveTexture = font.curveTexture();
		auto bandTexture = font.bandTexture();
		auto params = glm::vec4{slugEmsPerPixel(finalTransform, size), 0.0f, 0.0f};

		drawing.draw<ro::RenderItem>(
			finalTransform,
			[vertices, indices]() {
				if (vertices.size() > std::numeric_limits<ro::IndexBuffer::index_type>::max()
				 || bgfx::getAvailTransientVertexBuffer(static_cast<uint32_t>(vertices.size()), ro::FontVertex::mLayout) < vertices.size()
				 || bgfx::getAvailTransientIndexBuffer(static_cast<uint32_t>(indices.size())) < indices.size()) {
					spdlog::warn("No transient buffers available");
					return;
				}

				TransientVertexBuffer tvb{ std::span(vertices) };
				TransientIndexBuffer tib{ std::span(indices) };
				tvb.bind();
				tib.bind();
			},
			[curveTexture, bandTexture, params](Renderer& renderer) {
				auto& renderResources = renderer.resources();
				bgfx::setTexture(0, renderResources.get<"s_curveData">().handle(), curveTexture);
				bgfx::setTexture(1, renderResources.get<"s_bandData">().handle(), bandTexture);
				renderResources.get<"u_params">().setVec4(params);
			},
			resources.get<"font">().handle(),
			glm::vec4{color},
			ro::Sampler{},
			ro::Sampler{}
		);
	}
}

void Text::draw(Drawing& drawing, const glm::vec2& position, const std::string_view text, const float size, const Color color, const FontManager::Font efont) {
	drawing.mQueuedText.push_back({
		.mTransform = drawing.transform(),
		.mPosition = position,
		.mText = std::string{text},
		.mSize = size,
		.mColor = color,
		.mFont = efont
	});
}

void Text::draw(Drawing& drawing, const glm::vec2& position, const std::u16string_view text, const float size, const Color color, const FontManager::Font efont) {
	drawing.mQueuedText.push_back({
		.mTransform = drawing.transform(),
		.mPosition = position,
		.mText = std::u16string{text},
		.mSize = size,
		.mColor = color,
		.mFont = efont
	});
}

void Text::flush(Drawing& drawing) {
	auto queuedText = std::move(drawing.mQueuedText);
	drawing.mQueuedText.clear();
	if (queuedText.empty()) {
		return;
	}

	for (const auto& queuedDraw : queuedText) {
		std::visit([&](const auto& text) {
			drawTextNow(drawing, queuedDraw.mTransform, queuedDraw.mPosition, text, queuedDraw.mSize, queuedDraw.mColor, queuedDraw.mFont);
		}, queuedDraw.mText);
	}
}
