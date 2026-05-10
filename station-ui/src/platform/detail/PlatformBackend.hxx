/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "IPlatformBackend.hxx"

namespace sui::detail {
	template<typename RenderBackend_t, typename ToolbarBackend_t>
	struct PlatformBackend : public IPlatformBackend {
		PlatformBackend() = default;
		~PlatformBackend() override = default;

		IRenderBackend& getRenderBackend() override { return mRenderBackend; }
		IToolbarBackend& getToolbarBackend() override { return mToolbarBackend; }
	private:
		RenderBackend_t mRenderBackend{};
		ToolbarBackend_t mToolbarBackend{};
	};
}