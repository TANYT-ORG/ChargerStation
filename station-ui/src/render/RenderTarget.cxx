/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "RenderTarget.hxx"

#include "Renderer.hxx"

#include <bgfx/bgfx.h>
#include <util/assert.hxx>

#include <spdlog/spdlog.h>

using namespace sui;
using namespace sui::ro;

constexpr float getDownsampleFactor(const uint8_t mode) {
	ASSERT(mode != 0, "Shouldn't reach this func for full downsample");
	return 1.0f / static_cast<float>(mode);
}

RenderTarget::RenderTarget(Renderer& renderer, const Type type, const uint8_t downsample)
	: mType(type), mDownsample(downsample), mDownsampleFactor(downsample == 0 ? 0.0f : getDownsampleFactor(downsample)),
	mBaseResolution(renderer.getResolution()), mActualResolution(downsample == 0 ? glm::vec2{ 1.0f, 1.0f } : mBaseResolution * mDownsampleFactor), mRenderer(&renderer) {
	if (mType == Type::DISPLAY) {
		return;
	}

	const auto format = type == Type::MASK ? bgfx::TextureFormat::Enum::R8 : bgfx::TextureFormat::Enum::RGBA8;
	const auto width = static_cast<uint16_t>(mActualResolution.x);
	const auto height = static_cast<uint16_t>(mActualResolution.y);
	mSurface = renderer.targetPool().acquire({ type, width, height, downsample, format });
	ASSERT(mSurface != nullptr && bgfx::isValid(mSurface->mFrameBuffer.handle()));
}

RenderTarget::~RenderTarget() {
	if (mRenderer != nullptr and mSurface != nullptr and mType != Type::DISPLAY) {
		mRenderer->targetPool().release(mSurface);
	}
}

const FrameBuffer& RenderTarget::getFrameBuffer() const {
	if (mSurface != nullptr) {
		return mSurface->mFrameBuffer;
	}
	return DEFAULT_FRAMEBUFFER;
}

const RenderTexture* RenderTarget::getRenderTexture() const {
	if (mSurface != nullptr) {
		return &mSurface->mTexture;
	}
	return nullptr;
}

void RenderTarget::bindUniform(const uint8_t stage, const Uniform& uniform) const {
	ASSERT(mType != Type::DISPLAY, "You cannot bind the display output to a shader uniform!");
	ASSERT(mSurface != nullptr, "Render target has no surface to bind");
	mSurface->mTexture.bindTo(stage, uniform);
}
void RenderTarget::bindUniform(const uint8_t stage, const std::shared_ptr<Uniform>& uniform) const {
	if (not uniform) {
		spdlog::warn("Null uniform passed to RenderTarget::bindUniform");
		return;
	}
	bindUniform(stage, *uniform);
}


std::shared_ptr<RenderTarget> RenderTarget::makeDisplayTarget(Renderer& renderer) {
	return std::make_shared<RenderTarget>(renderer, Type::DISPLAY, 1);
}
