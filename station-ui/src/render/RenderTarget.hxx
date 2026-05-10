/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "FrameBuffer.hxx"
#include "PassHandle.hxx"
#ifdef DEBUG
#include <spdlog/spdlog.h>
#endif

#include <memory>

namespace sui {
	struct Renderer;
	namespace ro {
		struct PooledRenderSurface;

		struct RenderTarget {
			enum struct Type {
				// COLOR - The "normal" layer type
				// Use this if you want to draw with color to the layer
				COLOR,
				// (DEPRECATED!) MASK - Used to create a mask layer
				// You can only draw white or transparent/black to this layer.
				// draw any shape or combination of shapes to this later in white.
				// once popped, the next layer drawn will be blitted with this as the mask.
				// anything in white on this layer will be replaced with the color of the next layer.
				// you can also use shading to blend, but that can be complicated.
				MASK,
				// Display - Similar to COLOR, but for a special case
				// This won't create a render texture, but rather use the default framebuffer for output
				// It will point the render target to the output you see on the display (hence the name)
				DISPLAY
			};

			// downsample values: 0 = Full (1x1), 1 = None (Full res), 2 = 2x Downsample, 3 = 3x, ...
			explicit RenderTarget(Renderer& renderer, Type type = Type::COLOR, uint8_t downsample = 1);
			~RenderTarget();

			[[nodiscard]] const FrameBuffer& getFrameBuffer() const;
			[[nodiscard]] glm::vec2 getActualResolution() const { return mActualResolution; }

			[[nodiscard]] const RenderTexture* getRenderTexture() const;

			void bindUniform(uint8_t stage, const Uniform& uniform) const;
			void bindUniform(uint8_t stage, const std::shared_ptr<Uniform>& uniform) const;

			static std::shared_ptr<RenderTarget> makeDisplayTarget(Renderer& renderer);

			[[nodiscard]] Type type() const { return mType; }

			void drawnBy(const PassHandle handle) {
#ifdef DEBUG
				mLastDrawn = handle;
#endif
			}

			void debugNowRendered() const {
#ifdef DEBUG
				spdlog::info("Last drawn by pass: {}", mLastDrawn.mValue);
#endif
			};
		private:
			Type mType = Type::COLOR;
			uint8_t mDownsample = 1;
			float mDownsampleFactor = 1.0f;
			glm::vec2 mBaseResolution{};
			glm::vec2 mActualResolution{};
			Renderer* mRenderer = nullptr;
			std::shared_ptr<PooledRenderSurface> mSurface{};
#ifdef DEBUG
			PassHandle mLastDrawn{};
#endif
		};
	}
}
