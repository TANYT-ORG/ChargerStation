/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <render/Mesh.hxx>
#include <render/Sampler.hxx>
#include <Color.hxx>

namespace sdu {
	struct Drawing;

	using namespace sui;
	using namespace sui::ro;

	struct Mesh {
		static void draw(Drawing& drawing, const mesh_bind_fn& mesh = {}, bgfx::ProgramHandle program = { bgfx::kInvalidHandle }, glm::vec4 color = Colors::WHITE, const Sampler& texture = {}, const Sampler& mask = {});
	};
}