#pragma once

#include "Texture.hxx"

#include <glm/vec2.hpp>

#include <string_view>

namespace sui::ro {
	struct Image : public Texture {
		explicit Image(std::string_view imageData);
		glm::vec2 mSize{};
	};
}