/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "AndroidRenderBackend.hxx"

#include "../Window.hxx"
#include "../../util/assert.hxx"

#include <SDL3/SDL.h>
#include <bgfx/platform.h>

#include <EGL/egl.h>
#include <GLES/gl.h>
#include <GLES/glext.h>
#include <GLES/glplatform.h>
#include <GLES3/gl3.h>

sui::droid::AndroidRenderBackend::AndroidRenderBackend() = default;

void sui::droid::AndroidRenderBackend::initializeWindow(Window& window) {
    bgfx::renderFrame();

	bgfx::Init init{};
	init.debug = BGFX_DEBUG_TEXT;
	init.type = bgfx::RendererType::OpenGLES;
	init.resolution.width = 1280;
	init.resolution.height = 720;
	init.resolution.reset = BGFX_RESET_VSYNC;

    auto androidWindow = SDL_GetPointerProperty(SDL_GetWindowProperties(window.getSDLWindow()), SDL_PROP_WINDOW_ANDROID_WINDOW_POINTER, 0);
	init.platformData.nwh = androidWindow;

	ASSERT(bgfx::init(init), "BGFX Init failed!");
}

void sui::droid::AndroidRenderBackend::beginFrame(const Renderer& renderer) {}
void sui::droid::AndroidRenderBackend::endFrame(const Renderer& renderer) {}
