/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "NTRenderBackend.hxx"

#include "../Window.hxx"
#include "../../util/assert.hxx"

#include <SDL3/SDL.h>
#include <bgfx/platform.h>

using namespace sui;
using namespace sui::nt;

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>

void NTRenderBackend::initializeWindow(Window& window) {
	auto hwnd = static_cast<HWND>(SDL_GetPointerProperty(SDL_GetWindowProperties(window.getSDLWindow()),
														 SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL));

	bgfx::Init init{};
	init.debug = BGFX_DEBUG_TEXT;
	init.type = bgfx::RendererType::Count;
	init.resolution.width = 1280;
	init.resolution.height = 720;
	init.resolution.reset = BGFX_RESET_VSYNC;
	init.platformData.nwh = hwnd;
	bgfx::setPlatformData(init.platformData);
	bgfx::renderFrame();
	ASSERT(bgfx::init(init), "BGFX Init failed!");
}

void NTRenderBackend::beginFrame(const Renderer& renderer) {

}
void NTRenderBackend::endFrame(const Renderer& renderer) {

}
