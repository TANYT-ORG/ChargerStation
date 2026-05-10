/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Color.hxx"

#include <bgfx/bgfx.h>

namespace sui::ro
{
	struct Uniform
	{
		constexpr Uniform() noexcept = default;
		constexpr Uniform(Uniform&&) noexcept = default;

		Uniform(const char* name, bgfx::UniformType::Enum type);
		constexpr ~Uniform() {
			if !consteval {
				if (bgfx::isValid(mHandle)) {
					bgfx::destroy(mHandle);
				}
			}
		}

		void set(const void* value) const;
		void setVec4(const glm::vec4& value) const;
		void setColor(Color color) const;

		[[nodiscard]] bgfx::UniformHandle handle() const { return mHandle; };
	private:
		bgfx::UniformHandle mHandle{};
	};
}