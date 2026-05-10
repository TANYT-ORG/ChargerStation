/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "ShaderProgram.hxx"

#include <util/assert.hxx>

using namespace sui;
using namespace sui::ro;

ShaderProgram::ShaderProgram(const Shader& vertex, const Shader& fragment)
	: mHandle{ bgfx::createProgram(vertex.handle(), fragment.handle()) }
{
	ASSERT(bgfx::isValid(mHandle));
}
