#pragma once

#include "Input.hxx"

#include <event/Event.hxx>

#include <glm/vec2.hpp>

namespace sui {
	struct TouchInput : public Input {
		uint64_t mTouchId;
		uint64_t mFingerId;
		glm::vec2 mPosition{};
		float mPressure = 0.0f;
	};

	struct TouchDown : public TouchInput, public Event<TouchDown> {};
	struct TouchUp : public TouchInput, public Event<TouchUp> {};
	struct TouchMotion : public TouchInput, public Event<TouchMotion> {
		glm::vec2 mMotion{};
	};
}