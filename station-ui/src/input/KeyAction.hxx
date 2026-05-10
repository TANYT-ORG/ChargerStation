#pragma once

#include "Input.hxx"
#include <event/Event.hxx>

#include <cstdint>

namespace sui {
	struct KeyAction final : public Input, public Event<KeyAction> {
		uint32_t mKey = 0;
		uint32_t mMod = 0;
		bool mDown = false;
	};
}
