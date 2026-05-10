#pragma once

#include "RenderPass.hxx"
#include "PassRef.hxx"

#include <vector>

namespace sui::ro {
	struct RenderGraph {
		Renderer& mRenderer;
		std::vector<RenderPass> mRenderPasses{};
		std::vector<PassHandle> mDrawOrder{};

		// Create a new pass and return a lightweight handle/ref to configure it.
		PassRef pass();

		// Finalize a pass into the frame's draw order.
		void submit(PassHandle pass);
		void render();
		void reset();
	};
}
