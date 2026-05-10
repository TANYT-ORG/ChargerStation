#pragma once

#include "Camera.hxx"
#include "RenderItem.hxx"
#include "RenderTarget.hxx"

#include <vector>

namespace sui::ro {
	struct RenderPass {
		Camera mCamera{};
		std::vector<RenderItem> mItems{};

		// Rendering state
		std::shared_ptr<RenderTarget> mTarget{};
		bool mRendered = false;

		// Debug
#ifdef DEBUG
		std::string mViewName = "Pass";
		PassHandle mHandle;
#endif

		void add(const RenderItem& item);
		decltype(auto) emplace(auto&&... args) {
			return mItems.emplace_back(std::forward<decltype(args)>(args)...);
		}
		void render(Renderer& renderer, REL_CONST View& view);

		void setTarget(const std::shared_ptr<RenderTarget>& target);
	};
}