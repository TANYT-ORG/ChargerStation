/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "detail/IPlatformBackend.hxx"

#include <memory>

namespace sui {
	// Common interface for different platforms
	struct Platform {
		Platform();
		[[nodiscard]] detail::IPlatformBackend& getBackend() const { return *mBackend; };
	private:
		std::unique_ptr<detail::IPlatformBackend> mBackend = nullptr;
	};
}