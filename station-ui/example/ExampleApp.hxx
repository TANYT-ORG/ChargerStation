#pragma once

// Include the base app type
#include <App.hxx>

namespace sui {
	// Forward declarations keep the header light; the full definitions live in the .cxx.
	struct Renderer;
	struct FontManager;

	// ExampleApp is the sandbox/demo application used to experiment with controls and screens.
	struct ExampleApp : public App {
		// The constructor is explicit here mostly to show where custom startup code would go.
		ExampleApp();

		// Called after App has created its core systems (renderer, font manager, input, ...).
		void onAppStart() override;
		// Called once per frame. Most examples build their screen and submit drawing here.
		void onAppLoop() override;
	};
}
