#include "RenderItem.hxx"

#include "Renderer.hxx"

#include <bgfx/bgfx.h>

using namespace sui;
using namespace sui::ro;

void RenderItem::render(Renderer& renderer, const View& view) const {
	// Get render resources
	auto& resources = renderer.resources();

	// Bind the view
	view.bind();

	// Bind the transform
	mTransform.bind();

	// Bind the mesh
	mMeshBind();
	if (mBindState) {
		mBindState(renderer);
	}

	// Set the color uniform
	resources.get<"u_color">().setVec4(mColor);

	// Bind the texture(s)
	auto& graph = renderer.graph();
	if (mMaskSampler.valid()) {
		const auto result = mMaskSampler.resolve(graph);
		if (bgfx::isValid(result)) {
			bgfx::setTexture(1, resources.get<"s_mask">().handle(), result, mMaskSampler.flags());
		}
	}
	if (mColorSampler.valid()) {
		const auto result = mColorSampler.resolve(graph);
		if (bgfx::isValid(result)) {
			bgfx::setTexture(0, resources.get<"s_tex">().handle(), result, mColorSampler.flags());
		}
	}

	// Set the state
	bgfx::setState(Renderer::gBgfxState);

	// If this draw item didn't get a program (or its invalid)
	auto prog = mProgram;
	if (not bgfx::isValid(prog)) {
		// Get the default polygon shader from resources
		prog = resources.get<"poly">().handle();
	}

	// Submit the draw
	view.submit(prog);
}
