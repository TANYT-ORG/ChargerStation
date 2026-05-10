/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Texture.hxx"

#include <glm/vec2.hpp>

namespace sui::ro {
	struct RenderTexture : public Texture {
		explicit RenderTexture(glm::vec2 resolution, bgfx::TextureFormat::Enum format = bgfx::TextureFormat::RGBA8);
		RenderTexture(uint16_t width, uint16_t height, bgfx::TextureFormat::Enum format = bgfx::TextureFormat::RGBA8);
		RenderTexture(RenderTexture&& other) noexcept;
	};
}