/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#import <Cocoa/Cocoa.h>
#include "../Window.hxx"

#include <SDL3/SDL.h>

#include <bgfx/platform.h>
#include "../../util/assert.hxx"

bool setPlatformData(bgfx::PlatformData& pd, sui::Window& window) {
	SDL_Window* sdlWindow = window.getSDLWindow();

	NSWindow *nswindow = (__bridge NSWindow *)SDL_GetPointerProperty(SDL_GetWindowProperties(sdlWindow), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL);
	ASSERT(nswindow != nil, "Invalid window handle");

	pd.nwh = nswindow;
	pd.ndt = nullptr;
	pd.type = bgfx::NativeWindowHandleType::Default;
	pd.backBuffer = nullptr;
	pd.backBufferDS = nullptr;
	pd.context = nullptr;

	return true;
}