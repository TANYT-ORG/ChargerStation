/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "FrameBuffer.hxx"

using namespace sui;
using namespace sui::ro;

FrameBuffer::FrameBuffer(const RenderTexture& texture) : mHandle{ bgfx::createFrameBuffer(1, &texture.handle(), false) } {}
FrameBuffer::FrameBuffer(RenderTexture&& texture) : mHandle{ bgfx::createFrameBuffer(1, &texture.handle(), true) } {}
FrameBuffer::FrameBuffer(uint16_t width, uint16_t height, bgfx::TextureFormat::Enum format, uint64_t textureFlags) : mHandle{ bgfx::createFrameBuffer(width, height, format, textureFlags) } {}
FrameBuffer::FrameBuffer(FrameBuffer&& other) noexcept : mHandle{ other.mHandle } {
	other.mHandle.reset();
}
FrameBuffer::~FrameBuffer() {
	if (mHandle.has_value() and bgfx::isValid(mHandle.value()))
	{
		bgfx::destroy(mHandle.value());
	}
}
