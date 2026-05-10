/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "TextureLoader.hxx"

#include <bimg/bimg.h>
#include <util/assert.hxx>

#include "bx/error.h"

using namespace sui;

static void imageReleaseCb(void* _ptr, void* _userData)
{
	BX_UNUSED(_ptr);
	auto* imageContainer = (bimg::ImageContainer*)_userData;
	bimg::imageFree(imageContainer);
}

bgfx::TextureHandle TextureLoader::loadTexture(const std::vector<uint8_t>& data, uint16_t flags) {
	bgfx::TextureHandle handle = BGFX_INVALID_HANDLE;

	auto* imageContainer = new bimg::ImageContainer{};
	bx::Error err{};
	ASSERT(bimg::imageParse(*imageContainer, data.data(), data.size(), &err), "err: {}", err);

	const bgfx::Memory* mem = bgfx::makeRef(imageContainer->m_data, imageContainer->m_size, imageReleaseCb, imageContainer);
	ASSERT(bgfx::isTextureValid(0, false, imageContainer->m_numLayers, static_cast<bgfx::TextureFormat::Enum>(imageContainer->m_format), flags));

	handle = bgfx::createTexture2D(
		imageContainer->m_width,
		imageContainer->m_height,
		1 < imageContainer->m_numMips,
		imageContainer->m_numLayers,
		static_cast<bgfx::TextureFormat::Enum>(imageContainer->m_format),
		flags,
		mem
	);

	return handle;
}
