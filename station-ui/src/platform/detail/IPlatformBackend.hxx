/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

namespace sui::detail {
	struct IToolbarBackend;
	struct IRenderBackend;

	// Implement this to provide platform-specific functionality
	struct IPlatformBackend {
		IPlatformBackend() = default;
		virtual ~IPlatformBackend() = default;

		virtual IToolbarBackend& getToolbarBackend() = 0;
		virtual IRenderBackend& getRenderBackend() = 0;
	};
}