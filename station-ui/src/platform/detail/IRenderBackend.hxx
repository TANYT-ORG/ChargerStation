/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

namespace sui {
	struct Renderer;
	struct Window;

	namespace detail {
		struct IRenderBackend {
			virtual ~IRenderBackend() = default;

			virtual void initializeWindow(Window& window) = 0;
			virtual void beginFrame(const Renderer& renderer) = 0;
			virtual void endFrame(const Renderer& renderer) = 0;
		};
	}
}