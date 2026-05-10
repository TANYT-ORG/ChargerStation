/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/IToolbarBackend.hxx"

namespace sui::nix {
	struct UnixToolbarBackend : public detail::IToolbarBackend {
		~UnixToolbarBackend() override = default;

		void registerToolbar(const Toolbar& toolbar) override;
	};
}