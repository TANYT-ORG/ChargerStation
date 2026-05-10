#pragma once

#include <render/Sampler.hxx>
#include <Color.hxx>

#include <glm/vec2.hpp>

namespace sdu {
	struct Drawing;

	using namespace sui;
	using namespace sui::ro;

	struct Image {
		static void draw(Drawing& drawing, glm::vec2 min, glm::vec2 max, const Sampler& sampler = {}, Color color = Colors::WHITE, const Sampler& mask = {});
	};
}