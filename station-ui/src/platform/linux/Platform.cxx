/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "../Platform.hxx"

#include "UnixBackend.hxx"
#include "../../util/assert.hxx"

using namespace sui;
using namespace sui::detail;

Platform::Platform() {
	mBackend = std::make_unique<nix::UnixBackend>();
	ASSERT(mBackend != nullptr, "Backend could not be created");
}