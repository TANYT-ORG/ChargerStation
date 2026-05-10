/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <render/Sampler.hxx>
#include <Color.hxx>

namespace sdu {
	struct Drawing;

	using namespace sui;
	using namespace sui::ro;

	struct Blit {
		static void draw(Drawing& drawing, const Sampler& sampler, Color color = Colors::WHITE, const Sampler& mask = {});
	};
}