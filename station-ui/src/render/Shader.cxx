/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Shader.hxx"

#include <bgfx/embedded_shader.h>
#include <vector>

using namespace sui;
using namespace sui::ro;

Shader::~Shader()
{
	bgfx::destroy(mHandle);
}

std::vector<bgfx::UniformHandle> Shader::getUniforms() const
{
	auto count = bgfx::getShaderUniforms(mHandle);
	std::vector<bgfx::UniformHandle> uniforms(count);
	bgfx::getShaderUniforms(mHandle, uniforms.data());
	return uniforms;
}


Shader Shader::fromEmbedded(const bgfx::EmbeddedShader& shader, bgfx::RendererType::Enum rendererType, const char* name)
{
	return Shader{ bgfx::createEmbeddedShader(&shader, rendererType, name) };
}
