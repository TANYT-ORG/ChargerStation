/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Uniform.hxx"

using namespace sui;
using namespace sui::ro;

Uniform::Uniform(const char* name, const bgfx::UniformType::Enum type) : mHandle{ bgfx::createUniform(name, type) } {}

void Uniform::set(const void* value) const {
	bgfx::setUniform(mHandle, value);
}

void Uniform::setVec4(const glm::vec4& value) const {
	set(&value);
}

void Uniform::setColor(const Color color) const {
	setVec4(glm::vec4{ color });
}
