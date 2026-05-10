/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "RenderTexture.hxx"

#include <algorithm>

using namespace sui;
using namespace sui::ro;

RenderTexture::RenderTexture(const glm::vec2 resolution, const bgfx::TextureFormat::Enum format) : Texture(static_cast<uint16_t>(resolution.x), static_cast<uint16_t>(resolution.y), false, 1, format, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP) {}
RenderTexture::RenderTexture(const uint16_t width, const uint16_t height, const bgfx::TextureFormat::Enum format) : Texture(width, height, false, 1, format, BGFX_TEXTURE_RT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP) {}
RenderTexture::RenderTexture(RenderTexture&& other) noexcept : Texture(std::move(other)) {}
