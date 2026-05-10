/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "UnixRenderBackend.hxx"

#include "../Window.hxx"
#include "../../util/assert.hxx"

#include <SDL3/SDL.h>
#include <X11/Xlib.h>
#include <bgfx/platform.h>

#include <bit>

sui::nix::UnixRenderBackend::UnixRenderBackend() = default;

void sui::nix::UnixRenderBackend::initializeWindow(Window& window) {
	bgfx::Init init{};
	init.debug = BGFX_DEBUG_TEXT;
	init.type = bgfx::RendererType::Vulkan;
	init.resolution.width = 1280;
	init.resolution.height = 720;
	init.resolution.reset = BGFX_RESET_VSYNC;

	auto* sdlWindow = window.getSDLWindow();
	if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "x11") == 0) {
		auto* xdisplay = static_cast<Display*>(SDL_GetPointerProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_X11_DISPLAY_POINTER, NULL));
		auto xwindow = SDL_GetNumberProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_X11_WINDOW_NUMBER, 0);
		if (xdisplay && xwindow) {
			init.platformData.ndt = xdisplay;
			init.platformData.nwh = std::bit_cast<void*>(xwindow);
			init.platformData.type = bgfx::NativeWindowHandleType::Default;
		}
	} else if (SDL_strcmp(SDL_GetCurrentVideoDriver(), "wayland") == 0) {
		struct wl_display* display = static_cast<struct wl_display*>(SDL_GetPointerProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_WAYLAND_DISPLAY_POINTER, NULL));
		struct wl_surface* surface = static_cast<struct wl_surface*>(SDL_GetPointerProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_WAYLAND_SURFACE_POINTER, NULL));
		if (display && surface) {
			init.platformData.ndt = display;
			init.platformData.nwh = surface;
			init.platformData.type = bgfx::NativeWindowHandleType::Wayland;
		}
	}

	bgfx::setPlatformData(init.platformData);
	bgfx::renderFrame();
	ASSERT(bgfx::init(init), "BGFX Init failed!");
}

void sui::nix::UnixRenderBackend::beginFrame(const Renderer& renderer) {}
void sui::nix::UnixRenderBackend::endFrame(const Renderer& renderer) {}
