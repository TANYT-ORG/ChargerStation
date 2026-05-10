/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once
#include "Shader.hxx"

namespace sui::ro
{
	struct ShaderProgram
	{
		constexpr ShaderProgram() = default;
		ShaderProgram(const Shader& vertex, const Shader& fragment);
		constexpr ShaderProgram(ShaderProgram&& other) noexcept : mHandle{other.mHandle} {
			other.mHandle = {};
		}
		constexpr ~ShaderProgram() {
			if !consteval {
				if (bgfx::isValid(mHandle)) {
					bgfx::destroy(mHandle);
				}
			}
		}

		[[nodiscard]] constexpr bgfx::ProgramHandle handle() const { return mHandle; };
	private:
		bgfx::ProgramHandle mHandle;
	};
}