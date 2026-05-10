#include "Image.hxx"

#include <util/assert.hxx>

#include <stb_image.h>

#include <bit>

using namespace sui;
using namespace sui::ro;

Image::Image(const std::string_view imageData) : Texture([imageData] {
	int w, h, c;
	const auto* loaded = stbi_load_from_memory(reinterpret_cast<const uint8_t*>(imageData.data()), static_cast<int>(imageData.size()), &w, &h, &c, 4);
	ASSERT(loaded, "Yikes");
	c = 4;
	bgfx::TextureFormat::Enum format;
	switch (c) {
	case 3:
		format = bgfx::TextureFormat::RGB8;
		break;
	case 4:
	default:
		format = bgfx::TextureFormat::RGBA8;
		break;
	}
	const auto mem = bgfx::makeRef(loaded, w * h * c * sizeof(uint8_t), [](void* _ptr, void* _userData) {
		stbi_image_free(_userData);
	}, std::bit_cast<void*>(loaded));

	return Texture{static_cast<uint16_t>(w), static_cast<uint16_t>(h), false, 1, format, BGFX_SAMPLER_UVW_MIRROR, mem};
}()) {}