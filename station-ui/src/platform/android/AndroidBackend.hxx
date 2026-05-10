/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "../detail/PlatformBackend.hxx"
#include "../detail/NoToolbarBackend.hxx"

#include "AndroidRenderBackend.hxx"

namespace sui::droid {
	struct AndroidBackend
		: public detail::PlatformBackend<
			AndroidRenderBackend,
			NoToolbarBackend
		>
	{};
}