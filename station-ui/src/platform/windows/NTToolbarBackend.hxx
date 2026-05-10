/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/IToolbarBackend.hxx"

namespace sui::nt {
	struct NTToolbarBackend : public detail::IToolbarBackend {
		~NTToolbarBackend() override = default;

		void registerToolbar(const Toolbar& toolbar) override;
	};
}