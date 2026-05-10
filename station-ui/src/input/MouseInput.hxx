#pragma once

#include "Input.hxx"

#include <event/Event.hxx>

#include <glm/vec2.hpp>

namespace sui {
	struct MouseInput : public Input {
		enum struct Button : uint8_t {
			None = 0,
			Left,
			Right,
			Middle
		};
		glm::vec2 mPosition{};
	};
	struct MouseButton : public MouseInput, public Event<MouseButton> {
		Button mButton = Button::None;
		bool mPressed = false;
	};
	struct MouseMotion : public MouseInput, public Event<MouseMotion> {};
	struct MouseScroll : public MouseInput, public Event<MouseScroll> {
		glm::vec2 mScroll{};
	};
}