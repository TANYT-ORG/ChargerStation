/*
* (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "../Platform.hxx"

#include "WebBackend.hxx"

#include "../../util/assert.hxx"

using namespace sui;
using namespace sui::detail;

Platform::Platform() {
	mBackend = std::make_unique<web::WebBackend>();
	ASSERT(mBackend != nullptr, "Backend could not be created");
}
