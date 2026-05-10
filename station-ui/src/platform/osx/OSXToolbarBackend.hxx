/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "../detail/IToolbarBackend.hxx"

namespace sui::osx {
	struct OSXToolbarBackend : public detail::IToolbarBackend {
		~OSXToolbarBackend() override = default;

		void registerToolbar(const Toolbar& toolbar) override;
	};
}