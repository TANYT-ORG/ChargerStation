#pragma once

#include "Mesh.hxx"
#include "Sampler.hxx"
#include "Transform.hxx"
#include "View.hxx"

#include <Color.hxx>

#include <bgfx/bgfx.h>

namespace sui {
	struct Renderer;

	namespace ro {
		struct RenderItem {
			Transform mTransform{};
			mesh_bind_fn mMeshBind{};
			std::function<void(Renderer&)> mBindState{};
			bgfx::ProgramHandle mProgram{};
			glm::vec4 mColor = Colors::WHITE;
			Sampler mColorSampler{};
			Sampler mMaskSampler{};
			bool mFlattenIfSingleUse = false;

			void render(Renderer& renderer, const View& view) const;
		};
	}
}
