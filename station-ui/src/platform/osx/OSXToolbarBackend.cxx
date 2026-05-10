/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "OSXToolbarBackend.hxx"

using namespace sui;
using namespace sui::detail;
using namespace sui::osx;

extern void registerOSXToolbar(const Toolbar& toolbar);

void OSXToolbarBackend::registerToolbar(const Toolbar& toolbar) {
	registerOSXToolbar(toolbar);
}
