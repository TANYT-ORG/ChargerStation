/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

namespace sui {
	struct Toolbar;

	namespace detail {
		struct IToolbarBackend {
			virtual ~IToolbarBackend() = default;
			virtual void registerToolbar(const Toolbar& toolbar) = 0;
		};
	}
}