/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Renderer.hxx"

#include <App.hxx>
#include <platform/detail/IRenderBackend.hxx>

#include <bgfx/bgfx.h>

#include <ranges>

#include "RenderTarget.hxx"

using namespace sui;

Renderer::Renderer(App& app, Window& surface) : mApp(app), mSurface(surface) {
	auto& platform = mApp.getPlatform();
	auto& backend = platform.getBackend();
	auto& renderBackend = backend.getRenderBackend();
	renderBackend.initializeWindow(mSurface);

	//bgfx::setDebug(BGFX_DEBUG_TEXT | BGFX_DEBUG_STATS);
	bgfx::setDebug(BGFX_DEBUG_NONE);

	if (not mResources.has_value()) {
		mResources.emplace();
	}
	if (not mGraph.has_value()) {
		mGraph.emplace(*this);
	}
}

Renderer::~Renderer() {
	// Clear render resources
	mTargetPool.clear();
	mResources.reset();

	// Destroy bgfx
	bgfx::shutdown();
}

void Renderer::beginFrame() {
	mTargetPool.beginFrame();

	auto now = std::chrono::high_resolution_clock::now();
	mDeltaTime = now - mTLastFrame;
	mTLastFrame = now;

	mFrame++;
	if (now - mTLastCounted >= std::chrono::seconds(1)) {
		mActualFPS = mFrame;
		mFrame = 0;
		mTLastCounted = std::chrono::high_resolution_clock::now();
	}

	const auto resolution = mSurface.getClientSize();
	bgfx::reset(resolution.x, resolution.y, BGFX_RESET_VSYNC);
	//bgfx::reset(resolution.x, resolution.y, BGFX_RESET_NONE);
}

void Renderer::endFrame() {
	bgfx::frame();
	mTargetPool.endFrame();
}

void Renderer::drawDebugInfo() {
	bgfx::dbgTextClear();
	drawDebugText(0, 0, std::format("FPS: {:.2f} ({}) DT: {:.4f}", 1.0f / mDeltaTime.count(), mActualFPS, mDeltaTime.count()), 0x0A);
}

void Renderer::drawDebugText(uint16_t x, uint16_t y, std::string_view text, uint16_t c) {
	bgfx::dbgTextPrintf(x, y, c, text.data());
}

glm::vec2 Renderer::getResolution() const {
	return mSurface.getClientSize();
}

glm::vec4 Renderer::getSafeArea() const {
	return mSurface.getSafeArea();
}

glm::vec2 Renderer::getRenderScale() const {
	return getResolution() / glm::vec2{ mSurface.getSize() };
}

float Renderer::getDisplayScale() const {
	return mSurface.getDisplayScale();
}

std::shared_ptr<ro::RenderTarget> Renderer::getDisplayTarget() {
	if (not mDisplayTarget) {
		mDisplayTarget = ro::RenderTarget::makeDisplayTarget(*this);
	}
	return mDisplayTarget;
}

void Renderer::onEvent(WindowResizeEvent* event) {
	mDisplayTarget.reset();
	mTargetPool.clear();
}
