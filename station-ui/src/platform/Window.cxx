/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Window.hxx"

#include "detail/IToolbarBackend.hxx"
#include "../App.hxx"
#include "Platform.hxx"
#include "../util/assert.hxx"

#include <SDL3/SDL.h>
#include <spdlog/spdlog.h>

// Web only for SDL_SetWindowFillDocument
#ifdef SUI_PLATFORM_WEB
#include <SDL3/SDL_video.h>
#endif

using namespace sui;

Window::Window(App& app, int width, int height, std::string_view title) : mOwnerApp(app) {
	constexpr auto flags = 0
		| SDL_WINDOW_RESIZABLE
		| SDL_WINDOW_HIGH_PIXEL_DENSITY
#if defined(SUI_PLATFORM_WEB) and defined(CONFIG_RELEASE)
		| SDL_WINDOW_FILL_DOCUMENT
#endif
	;

	// Create SDL window
	mWindow = SDL_CreateWindow(
		title.data(),
		width,
		height,
		flags
	);
	ASSERT(mWindow != nullptr, "Failed to create SDL window: {}", SDL_GetError());

	SDL_PumpEvents();          // Run event loop once
}

Window::~Window() {
	if (mWindow) {
		SDL_DestroyWindow(mWindow);
		mWindow = nullptr;
	}
}

void Window::setToolbar(const Toolbar& toolbar) const {
	auto& platform = mOwnerApp.getPlatform();
	auto& platformBackend = platform.getBackend();
	auto& toolbarBackend = platformBackend.getToolbarBackend();
	toolbarBackend.registerToolbar(toolbar);
}

glm::ivec2 Window::getSize() const {
	glm::ivec2 size;
	SDL_GetWindowSize(mWindow, &size.x, &size.y);
	return size;
}

glm::ivec2 Window::getClientSize() const {
	glm::ivec2 size;
	SDL_GetWindowSizeInPixels(mWindow, &size.x, &size.y);
	return size;
}

glm::ivec4 Window::getSafeArea() const {
	SDL_Rect rect;
	ASSERT(SDL_GetWindowSafeArea(mWindow, &rect));
	return { rect.x, rect.y, rect.w, rect.h };
}

float Window::getDisplayScale() const {
	return SDL_GetWindowDisplayScale(mWindow);
}

void Window::startTextInput(const glm::vec4 region) const {
	updateTextInputRegion(region);
	SDL_StartTextInput(mWindow);
	spdlog::info("Start text input");
}

void Window::updateTextInputRegion(const glm::vec4 region, const int cursor) const {
	const SDL_Rect area{
		static_cast<int>(region.x),
		static_cast<int>(region.y),
		static_cast<int>(region.z - region.x),
		static_cast<int>(region.w - region.y)
	};
	SDL_SetTextInputArea(mWindow, &area, cursor);
	//spdlog::info("Update text input");
}

void Window::stopTextInput() const {
	SDL_StopTextInput(mWindow);
	spdlog::info("Stop text input");
}
