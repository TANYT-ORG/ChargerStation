/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Texture.hxx"

#include "Uniform.hxx"


#include <spdlog/spdlog.h>

using namespace sui;
using namespace sui::ro;

Texture::Texture(Texture&& other)  noexcept : mHandle(other.mHandle) {
	other.mHandle = {};
}

Texture::Texture(
	const uint16_t width, const uint16_t height,
	const bool hasMips, const uint16_t numLayers,
	const bgfx::TextureFormat::Enum format,
	const uint64_t flags, const bgfx::Memory* mem)
: mHandle{ bgfx::createTexture2D(width, height, hasMips, numLayers, format, flags, mem) } {}

Texture::Texture(uint16_t width, uint16_t height, bool hasMips, uint16_t numLayers, bgfx::TextureFormat::Enum format, uint64_t flags)
	: mHandle{ bgfx::createTexture2D(width, height, hasMips, numLayers, format, flags) } {}

void Texture::bindTo(const uint8_t stage, const Uniform& uniform) const {
	bgfx::setTexture(stage, uniform.handle(), mHandle);
}

void Texture::bindTo(uint8_t stage, const std::shared_ptr<Uniform>& uniform) const {
	if (not uniform) {
		spdlog::warn("Null uniform passed to Texture::bindTo");
		return;
	}
	bindTo(stage, *uniform);
}
