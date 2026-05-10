/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <string_view>

struct SDL_Window;

namespace sui {
	struct App;
	struct Toolbar;
	struct Window;

	struct Window {
		Window(App& app, int width, int height, std::string_view title);
		virtual ~Window();

		Window(Window&& other) noexcept : mOwnerApp(other.mOwnerApp), mWindow(other.mWindow) {}

		Window& operator=(Window&& other) noexcept {
			std::swap(*this, other);
			return *this;
		};

		Window(const Window&) = delete;
		Window& operator=(const Window&) = delete;

		[[nodiscard]] bool valid() const { return mWindow != nullptr; }

		void setToolbar(const Toolbar& toolbar) const;

		[[nodiscard]] SDL_Window* getSDLWindow() { return mWindow; }
		[[nodiscard]] const SDL_Window* getSDLWindow() const { return mWindow; }

		[[nodiscard]] glm::ivec2 getSize() const;
		[[nodiscard]] glm::ivec2 getClientSize() const;
		// Returns a glm::ivec4 of the safe area
		// x,y = position (min)
		// z,w = size (width, height)
		// Get max point by adding (z+x) and (w+y)
		[[nodiscard]] glm::ivec4 getSafeArea() const;

		[[nodiscard]] float getDisplayScale() const;

		void startTextInput(glm::vec4 region = {}) const;
		void updateTextInputRegion(glm::vec4 region, int cursor = 0) const;
		void stopTextInput() const;
	private:
		App& mOwnerApp;
		SDL_Window* mWindow = nullptr;
	};
}