/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <event/Observer.hxx>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

#include <bitset>

namespace sui {
	struct MouseButton;
	struct MouseMotion;
	struct TouchDown;
	struct TouchUp;
	struct TouchMotion;
	struct Window;

	struct InputManager :
		public Observer<MouseMotion>,
		public Observer<MouseButton>,
		public Observer<TouchDown>,
		public Observer<TouchMotion>,
		public Observer<TouchUp> {
		explicit InputManager();
		~InputManager() override;

		[[nodiscard]] const glm::vec2& getMousePosition() const {
			return mMousePos;
		};
		[[nodiscard]] bool isMousePressed(const uint8_t button = 1) const {
			return mMouseState.test(button);
		}

	private:
		void onEvent(MouseMotion* event) override;
		void onEvent(MouseButton* event) override;
		void onEvent(TouchDown* event) override;
		void onEvent(TouchMotion* event) override;
		void onEvent(TouchUp* event) override;

		glm::vec2 mMousePos{};
		std::bitset<16> mMouseState{};
	};
}
