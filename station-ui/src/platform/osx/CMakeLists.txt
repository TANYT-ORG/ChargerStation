project(Platform_OSX VERSION 1.0 LANGUAGES C CXX OBJC)
add_library(Platform_OSX STATIC)

target_sources(Platform_OSX PRIVATE
	"Platform.cxx"
	"OSXRenderBackend.cxx"
	"OSXRenderBackend.mm"
	"OSXToolbarBackend.cxx"
	"OSXToolbarBackend.mm"
)

target_link_libraries(Platform_OSX
	PRIVATE
	"-framework Cocoa"
	"-framework Foundation"
	bgfx
	PUBLIC
	Platform_Universal
	#libassert::assert
)

add_library(Platform ALIAS Platform_OSX)