/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Drawing.hxx"
#include "Mesh.hxx"

#include <render/Mesh.hxx>
#include <render/Renderer.hxx>

using namespace sui;
using namespace sdu;


void sdu::Mesh::draw(Drawing& drawing, const mesh_bind_fn& mesh, bgfx::ProgramHandle program, const glm::vec4 color, const Sampler& texture, const Sampler& mask) {
	auto& resources = drawing.mRenderer.resources();

	if (not bgfx::isValid(program)) {
		program = resources.get<"poly">().handle();
	}
	drawing.pushTransform({}, false);
	const auto realMask = [&]() -> Sampler {
		if (not mask.valid()) {
			return resources.get<"default_mask">().handle();
		}
		return mask;
	}();
	drawing.draw<RenderItem>(drawing.transform(), mesh, std::function<void(Renderer&)>{}, program, color, texture, realMask);
	drawing.popTransform();
}
