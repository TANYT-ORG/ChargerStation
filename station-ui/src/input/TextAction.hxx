#pragma once

#include <input/Input.hxx>

#include <string>

namespace sui {
	struct TextAction : public Input, public Event<TextAction> {
		std::string mText{};
	};
}