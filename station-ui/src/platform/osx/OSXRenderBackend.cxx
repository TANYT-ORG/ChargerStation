/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "OSXRenderBackend.hxx"

#include "../../util/assert.hxx"

#include <bgfx/platform.h>

using namespace sui;
using namespace sui::osx;

extern bool setPlatformData(bgfx::PlatformData& pd, Window& window);
void OSXRenderBackend::initializeWindow(Window& window) {
	bgfx::Init init{};
	init.debug = BGFX_DEBUG_TEXT;
	init.type = bgfx::RendererType::Metal;
	init.vendorId = BGFX_PCI_ID_APPLE;
	init.resolution.width = 1280;
	init.resolution.height = 720;
	init.resolution.reset = BGFX_RESET_VSYNC | BGFX_RESET_HIDPI;
	setPlatformData(init.platformData, window);
	bgfx::setPlatformData(init.platformData);
	bgfx::renderFrame();
	ASSERT(bgfx::init(init), "BGFX Init failed!");
}

void OSXRenderBackend::beginFrame(const Renderer& renderer) {

}
void OSXRenderBackend::endFrame(const Renderer& renderer) {

}
