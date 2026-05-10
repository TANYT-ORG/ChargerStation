/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/PlatformBackend.hxx"

#include "UnixRenderBackend.hxx"
#include "UnixToolbarBackend.hxx"

namespace sui::nix {
	struct UnixBackend
		: public detail::PlatformBackend<
			UnixRenderBackend,
			UnixToolbarBackend
		>
	{};
}