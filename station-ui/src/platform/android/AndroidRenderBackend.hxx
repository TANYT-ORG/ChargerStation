/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "../detail/IRenderBackend.hxx"

namespace sui::droid {
	struct AndroidRenderBackend : public detail::IRenderBackend {
		AndroidRenderBackend();
		~AndroidRenderBackend() override = default;

		void initializeWindow(Window &window) override;
		void beginFrame(const Renderer& renderer) override;
		void endFrame(const Renderer& renderer) override;
	};
}