/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "WebRenderBackend.hxx"

#include "../detail/PlatformBackend.hxx"
#include "../detail/NoToolbarBackend.hxx"

namespace sui::web {
	struct WebBackend
		: public detail::PlatformBackend<web::WebRenderBackend, NoToolbarBackend>
	{};
}
