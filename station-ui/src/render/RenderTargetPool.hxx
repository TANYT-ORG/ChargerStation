#pragma once

#include "RenderTarget.hxx"

#include <cstdint>
#include <memory>
#include <vector>

namespace sui::ro {
	struct RenderSurfaceDesc {
		RenderTarget::Type mType = RenderTarget::Type::COLOR;
		uint16_t mWidth = 0;
		uint16_t mHeight = 0;
		uint8_t mDownsample = 1;
		bgfx::TextureFormat::Enum mFormat = bgfx::TextureFormat::RGBA8;

		[[nodiscard]] bool operator==(const RenderSurfaceDesc& other) const = default;
	};

	struct PooledRenderSurface {
		explicit PooledRenderSurface(const RenderSurfaceDesc& desc);

		RenderSurfaceDesc mDesc{};
		RenderTexture mTexture;
		FrameBuffer mFrameBuffer;
		bool mInUse = false;
		uint64_t mLastUsedFrame = 0;
	};

	struct RenderTargetPool {
		static constexpr uint64_t gMaxIdleFrames = 120;

		std::shared_ptr<PooledRenderSurface> acquire(const RenderSurfaceDesc& desc);
		void release(const std::shared_ptr<PooledRenderSurface>& surface);
		void beginFrame();
		void endFrame();
		void clear();

		[[nodiscard]] uint64_t frame() const { return mFrame; }
	private:
		[[nodiscard]] static bool matches(const PooledRenderSurface& surface, const RenderSurfaceDesc& desc);
		void trim();

		uint64_t mFrame = 0;
		std::vector<std::shared_ptr<PooledRenderSurface>> mSurfaces{};
	};
}
