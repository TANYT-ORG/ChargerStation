#include "ExampleApp.hxx"

/*
 * This file is intentionally a "playground" entry point.
 * Uncomment one of the screen includes below and swap the screen type in onAppLoop()
 * when you want to explore a different example.
 */
//#include "screens/ControlsScreen.hxx"
#include "screens/DocumentationScreen.hxx"
//#include "screens/LeftRight.hxx"
#include "screens/LoadingScreen.hxx"
//#include "screens/ShrinkText.hxx"
//#include "screens/TopBottom.hxx"
#include "screens/HelloWorld.hxx"
//#include "screens/HelloButton.hxx"
//#include "screens/TextTest.hxx"
//#include "screens/WebsiteScreen.hxx"
//#include "screens/WindowScreen.hxx"

// Includes for draw units and render helpers used by the active example screens.
#include <draw/units/Drawing.hxx>
#include <draw/units/RectRounded.hxx>
#include <draw/units/Mesh.hxx>
#include <event/Dispatcher.hxx>
#include <render/MeshContext.hxx>
#include <render/TransientIndexBuffer.hxx>
#include <render/TransientVertexBuffer.hxx>
#include <ui/common/FormatLabel.hxx>

using namespace sui;

// You don't need to define a constructor if you default/leave it empty
ExampleApp::ExampleApp() = default;

// You don't need to define this if you don't use it. I'm just leaving it for example purposes
void ExampleApp::onAppStart() {}

// Debug overlay state. Like the dashboard, the example app keeps simple values here and
// exposes them to FormatLabel through member pointers.
struct DebugOverlayState {
	size_t mFPS = 0;
	union {
		glm::vec2 mScale{};
		struct {
			float mScaleX;
			float mScaleY;
		};
	};
	union {
		glm::vec4 mSafeArea{};
		struct {
			float mSafeAreaX;
			float mSafeAreaY;
			float mSafeAreaZ;
			float mSafeAreaW;
		};
	};
};
static inline DebugOverlayState gDebugState;

// The overlay itself is just another screen layered after the main example screen.
using DebugOverlay = Screen::state<&gDebugState>::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(HContainer).with<Shrink, [] {
			return Control.of(VContainer).cells<Shrink>().with<[] {
				return Control.of(FormatLabel.format<"FPS: {}">().uses<&DebugOverlayState::mFPS>().align<AlignmentX::Left, AlignmentY::Center>());
			}>().with<[] {
				return Control.of(FormatLabel.format<"Scale: {},{}">().uses<&DebugOverlayState::mScaleX, &DebugOverlayState::mScaleY>().align<AlignmentX::Left, AlignmentY::Center>());
			}>().with<[] {
				return Control.of(FormatLabel.format<"SafeArea: ({},{}),({},{})">().uses<&DebugOverlayState::mSafeAreaX, &DebugOverlayState::mSafeAreaY, &DebugOverlayState::mSafeAreaZ, &DebugOverlayState::mSafeAreaW>().align<AlignmentX::Left, AlignmentY::Center>());
			}>();
		}>();
	}>();
}>;

// Runs every frame of our app.
void ExampleApp::onAppLoop() {
	auto& renderer = get<Renderer>();

	// Start a fresh CPU-side draw list for this frame.
	Drawing drawing{ renderer };
	drawing.draw<sdu::Rect>(glm::vec2{}, drawing.getResolution(), Colors::WHITE);

	// Swap this type to whichever example screen you want to inspect.
	static DocumentationScreen screen;
	screen.calcLayout(drawing);
	screen.draw(drawing);

	static DebugOverlay overlay;
	gDebugState.mFPS = drawing.getFPS();
	gDebugState.mScale = drawing.getRenderScale();
	gDebugState.mSafeArea = drawing.getSafeArea();

	overlay.calcLayout(drawing);
	overlay.draw(drawing);

	drawing.submit(renderer.getDisplayTarget());
}

// Define a program entry (int main(argc, argv) ...)
APP_ENTRY(ExampleApp);
