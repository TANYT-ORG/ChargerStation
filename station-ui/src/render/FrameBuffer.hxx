/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "RenderTexture.hxx"

#include <bgfx/bgfx.h>

#include <optional>

namespace sui::ro {
	struct FrameBuffer {
		explicit FrameBuffer(const RenderTexture& texture);
		explicit FrameBuffer(RenderTexture&& texture);
		// DO NOT USE THIS CONSTRUCTOR UNLESS YOU KNOW WHAT YOU'RE DOING!!!!
		explicit constexpr FrameBuffer(bgfx::FrameBufferHandle handle) : mHandle(handle) {}
		FrameBuffer(uint16_t width, uint16_t height, bgfx::TextureFormat::Enum format, uint64_t textureFlags);
		FrameBuffer(FrameBuffer&& other) noexcept;
		~FrameBuffer();

		[[nodiscard]] bgfx::FrameBufferHandle handle() const { return mHandle.value(); };
	private:
		std::optional<bgfx::FrameBufferHandle> mHandle;
	};
	static inline auto DEFAULT_FRAMEBUFFER = FrameBuffer{ BGFX_INVALID_HANDLE };
}
