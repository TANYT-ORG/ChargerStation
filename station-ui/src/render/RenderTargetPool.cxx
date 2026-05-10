#include "RenderTargetPool.hxx"

#include "RenderTarget.hxx"

#include <algorithm>

using namespace sui::ro;

PooledRenderSurface::PooledRenderSurface(const RenderSurfaceDesc& desc)
	: mDesc(desc), mTexture(desc.mWidth, desc.mHeight, desc.mFormat), mFrameBuffer(mTexture) {}

bool RenderTargetPool::matches(const PooledRenderSurface& surface, const RenderSurfaceDesc& desc) {
	return surface.mDesc == desc;
}

std::shared_ptr<PooledRenderSurface> RenderTargetPool::acquire(const RenderSurfaceDesc& desc) {
	for (auto& surface : mSurfaces) {
		if (surface != nullptr and not surface->mInUse and matches(*surface, desc)) {
			surface->mInUse = true;
			surface->mLastUsedFrame = mFrame;
			return surface;
		}
	}

	auto surface = std::make_shared<PooledRenderSurface>(desc);
	surface->mInUse = true;
	surface->mLastUsedFrame = mFrame;
	mSurfaces.emplace_back(surface);
	return surface;
}

void RenderTargetPool::release(const std::shared_ptr<PooledRenderSurface>& surface) {
	if (surface == nullptr) {
		return;
	}

	surface->mInUse = false;
	surface->mLastUsedFrame = mFrame;
}

void RenderTargetPool::beginFrame() {
	++mFrame;
}

void RenderTargetPool::endFrame() {
	trim();
}

void RenderTargetPool::clear() {
	mSurfaces.clear();
}

void RenderTargetPool::trim() {
	std::erase_if(mSurfaces, [&](const auto& surface) {
		if (surface == nullptr or surface->mInUse) {
			return false;
		}

		return mFrame > surface->mLastUsedFrame and (mFrame - surface->mLastUsedFrame) > gMaxIdleFrames;
	});
}
