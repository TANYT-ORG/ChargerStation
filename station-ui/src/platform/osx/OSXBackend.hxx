/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/PlatformBackend.hxx"

#include "OSXRenderBackend.hxx"
#include "OSXToolbarBackend.hxx"

namespace sui::osx {
	struct OSXBackend
		: public detail::PlatformBackend<
			OSXRenderBackend,
			OSXToolbarBackend
		>
	{};
}