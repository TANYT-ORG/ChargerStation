/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <Color.hxx>

#include <bgfx/bgfx.h>

#include <memory>

namespace sui::ro {
	struct Uniform;
	struct Texture {
		Texture() = default;
		Texture(Texture&&) noexcept;
		Texture(uint16_t width, uint16_t height, bool hasMips, uint16_t numLayers, bgfx::TextureFormat::Enum format, uint64_t flags, const bgfx::Memory* mem);
		Texture(uint16_t width, uint16_t height, bool hasMips, uint16_t numLayers, bgfx::TextureFormat::Enum format, uint64_t flags);
		Texture(const uint16_t width, const uint16_t height, const bgfx::TextureFormat::Enum format = bgfx::TextureFormat::RGBA8, auto fillColor = Colors::WHITE,
				const bool hasMips = false, const uint16_t numLayers = 1, const uint64_t flags = 0)
			: mHandle{ bgfx::createTexture2D(width, height, hasMips, numLayers, format, flags, bgfx::copy(&fillColor, sizeof(fillColor))) } {}
		constexpr ~Texture() {
			if !consteval {
				if (bgfx::isValid(mHandle)) {
					bgfx::destroy(mHandle);
				}
			}
		}

		void bindTo(uint8_t stage, const Uniform& uniform) const;
		void bindTo(uint8_t stage, const std::shared_ptr<Uniform>& uniform) const;
		[[nodiscard]] const bgfx::TextureHandle& handle() const { return mHandle; };
		[[nodiscard]] bool valid() const { return bgfx::isValid(mHandle); }
	private:
		bgfx::TextureHandle mHandle{};
	};
}
