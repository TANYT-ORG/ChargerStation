/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "WebRenderBackend.hxx"

#include "../Window.hxx"
#include "../../util/assert.hxx"

#include <SDL3/SDL.h>
#include <bgfx/platform.h>

static_assert(BGFX_CONFIG_MULTITHREADED == 0, "Multithreaded is not allowed on web builds!");

using namespace sui;
using namespace sui::web;

void WebRenderBackend::initializeWindow(Window& window) {
	bgfx::Init init{};
	init.debug = BGFX_DEBUG_TEXT;
	init.type = bgfx::RendererType::Count;
	init.resolution.width = window.getClientSize().x;
	init.resolution.height = window.getClientSize().y;
	init.resolution.reset = BGFX_RESET_VSYNC;
	init.platformData.nwh = (void*)"#canvas";
	init.limits.maxEncoders = 1;
	bgfx::setPlatformData(init.platformData);
	//bgfx::renderFrame();
	ASSERT(bgfx::init(init), "BGFX Init failed!");
	std::printf("WebRenderBackend initialized!\n");
}

void WebRenderBackend::beginFrame(const Renderer& renderer) {

}
void WebRenderBackend::endFrame(const Renderer& renderer) {

}
