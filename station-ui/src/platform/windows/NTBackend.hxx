/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/PlatformBackend.hxx"

#include "NTRenderBackend.hxx"
#include "NTToolbarBackend.hxx"

namespace sui::nt {
	struct NTBackend
		: public detail::PlatformBackend<
			NTRenderBackend,
			NTToolbarBackend
		>
	{};
}