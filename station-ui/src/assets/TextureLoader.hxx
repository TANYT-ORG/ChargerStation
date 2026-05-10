/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <bgfx/bgfx.h>

#include <vector>

namespace sui {
	struct TextureLoader {
		static bgfx::TextureHandle loadTexture(const std::vector<uint8_t>& data, uint16_t flags = BGFX_TEXTURE_NONE | BGFX_SAMPLER_NONE);
	};
}