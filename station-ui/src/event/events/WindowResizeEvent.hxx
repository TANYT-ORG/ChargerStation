/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <event/Event.hxx>

#include <glm/glm.hpp>

namespace sui {
	struct WindowResizeEvent : public Event<WindowResizeEvent>
	{
		struct Window* mWindow = nullptr;
		glm::vec2 mNewSize{};
	};
}
