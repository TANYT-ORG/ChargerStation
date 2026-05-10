/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "IToolbarBackend.hxx"

#pragma once

namespace sui {
	struct NoToolbarBackend : public detail::IToolbarBackend {
		~NoToolbarBackend() override = default;
		void registerToolbar(const Toolbar& toolbar) override {};
	};
}