/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "../Platform.hxx"

#include "AndroidBackend.hxx"

#include "../../util/assert.hxx"

using namespace sui;
using namespace sui::detail;

Platform::Platform() {
	mBackend = std::make_unique<droid::AndroidBackend>();
	ASSERT(mBackend != nullptr, "Backend could not be created");
}