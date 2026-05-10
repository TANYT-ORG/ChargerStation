/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <bgfx/bgfx.h>

#include <vector>

namespace bgfx
{
	struct EmbeddedShader;
}
namespace sui::ro
{
	struct Shader
	{
		explicit Shader(const bgfx::ShaderHandle handle) : mHandle(handle) {}
		~Shader();

		[[nodiscard]] bgfx::ShaderHandle handle() const { return mHandle; }
		[[nodiscard]] std::vector<bgfx::UniformHandle> getUniforms() const;

		static Shader fromEmbedded(const bgfx::EmbeddedShader& shader, bgfx::RendererType::Enum rendererType, const char* name);
	private:
		bgfx::ShaderHandle mHandle;
	};
}