/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include <App.hxx>

#include <assets/SDLAssetLoader.hxx>
#include <event/events/WindowResizeEvent.hxx>
#include <event/Dispatcher.hxx>
#include <font/FontManager.hxx>
#include <input/MouseInput.hxx>
#include <input/KeyAction.hxx>
#include <input/TextAction.hxx>
#include <input/TouchInput.hxx>
#include <input/InputManager.hxx>
#include <render/Renderer.hxx>

#include <SDL3/SDL.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

using namespace sui;

static App* gAppInstance = nullptr;

App& App::inst() {
	// App behaves like a process-wide singleton. The helper keeps the call sites short.
	ASSERT(gAppInstance != nullptr, "App was never constructed");
	return *gAppInstance;
}
App::App() : mMainWindow(createWindow(1280, 720, "Dashboard App")) {
	if (not gAppInstance) {
		gAppInstance = this;
	}
	// SDL owns the platform event loop/windowing integration for every backend here.
	if (!SDL_Init(SDL_INIT_EVENTS)) {
		ASSERT(false, "SDL init failed: {}", SDL_GetError());
	}
	// The backup loader points at the debug assets directory so local assets can override
	// packaged assets while iterating in development builds.
	mAssetLoader = std::make_unique<SDLAssetLoader>();
	mAssetLoader->backupLoader(std::make_unique<SDLAssetLoader>(DEBUG_ASSETS_DIR));

	registerSystem<Dispatcher>();

	// Create the renderer for the app using the app's window
	registerSystem<Renderer>(*this, mMainWindow);

	// Create the font manager for the app using the asset loader to load the fonts
	registerSystem<FontManager>(*this);

	registerSystem<InputManager>();
}

App::~App() {
	destroySystem<FontManager>();
	destroySystem<Renderer>();

	mWindows.clear();
	SDL_Quit();

	//destroySystem<ScreenManager>();
	destroySystem<InputManager>();
	destroySystem<Dispatcher>();
}

Window& App::createWindow(int width, int height, std::string_view title) {
	return mWindows.emplace_back(*this, width, height, title);
}

void emscripten_loop(void* app_ptr) {
	const auto self = static_cast<App*>(app_ptr);
	self->loop();
}

int App::run() {
	onAppStart();
	auto& renderer = get<Renderer>();

	// Renderer initialization has to happen before entering the frame loop because several
	// screens query the render scale or resources on the first frame.
	[[maybe_unused]] const auto scale = renderer.getRenderScale();
#ifdef __EMSCRIPTEN__
	// Browsers own the main loop, so Emscripten repeatedly calls back into App::loop().
	emscripten_set_main_loop_arg(&emscripten_loop, this, 0, true);
#else
	while (!mWindows.empty()) {
		loop();
	}
#endif

	return 0;
}

void App::loop() {
	auto& renderer = get<Renderer>();

	if (mWindows.empty()) {
		return;
	}

	auto& dispatcher = get<Dispatcher>();
	// SDL converts OS input/window messages into a single cross-platform event stream.
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
		case SDL_EVENT_QUIT:
			mWindows.clear();
			return;
		case SDL_EVENT_MOUSE_MOTION: {
			MouseMotion motionEvent;
#ifdef SUI_PLATFORM_WINDOWS
			// Windows reports pixels in window space. Divide by display scale so hit-testing
			// lines up with the higher-resolution render target on HiDPI monitors.
			motionEvent.mPosition = glm::vec2{ event.motion.x, event.motion.y } / renderer.getDisplayScale();
#else
			motionEvent.mPosition = glm::vec2{ event.motion.x, event.motion.y };
#endif
			dispatcher.triggerEvent(&motionEvent);
			break;
		}
		/*case SDL_EVENT_WILL_ENTER_BACKGROUND:
			destroySystem<DrawContext>();
			destroySystem<Renderer>();
			break;
		case SDL_EVENT_DID_ENTER_FOREGROUND:
			registerSystem<Renderer>(*this, mMainWindow);
			registerSystem<DrawContext>(get<Renderer>(), &get<FontManager>());
			break;*/
		case SDL_EVENT_MOUSE_BUTTON_UP:
		case SDL_EVENT_MOUSE_BUTTON_DOWN: {
			MouseButton buttonEvent;
#ifdef SUI_PLATFORM_WINDOWS
			buttonEvent.mPosition = glm::vec2 { event.button.x, event.button.y } / renderer.getDisplayScale();
#else
			buttonEvent.mPosition = glm::vec2 { event.button.x, event.button.y };
#endif
			buttonEvent.mButton = static_cast<MouseInput::Button>(event.button.button);
			buttonEvent.mPressed = event.button.down;
			dispatcher.triggerEvent(&buttonEvent);
			break;
		}
		case SDL_EVENT_MOUSE_WHEEL: {
			MouseScroll scrollEvent;
#ifdef SUI_PLATFORM_WINDOWS
			scrollEvent.mPosition = glm::vec2 { event.wheel.mouse_x, event.wheel.mouse_y } / renderer.getDisplayScale();
#else
			scrollEvent.mPosition = glm::vec2 { event.wheel.mouse_x, event.wheel.mouse_y };
#endif

#ifndef SUI_PLATFORM_OSX
			// SDL uses a different wheel sign convention than the UI expects on most platforms.
			scrollEvent.mScroll = { -event.wheel.x, -event.wheel.y };
#else
			scrollEvent.mScroll = { -event.wheel.x, event.wheel.y };
#endif
			if (SDL_MOUSEWHEEL_FLIPPED == event.wheel.direction) {
				scrollEvent.mScroll *= -1.0f;
			}
			dispatcher.triggerEvent(&scrollEvent);
			break;
		}
		case SDL_EVENT_WINDOW_RESIZED:
		{
			for (auto& window : mWindows)
			{
				if (event.window.windowID == SDL_GetWindowID(window.getSDLWindow()))
				{
					WindowResizeEvent resized;
					resized.mWindow = &window;
					resized.mNewSize = glm::vec2{ event.window.data1, event.window.data2 };
					dispatcher.triggerEvent(&resized);
				}
			}
            break;
		}
		case SDL_EVENT_FINGER_DOWN: {
			TouchDown touchEvent;
			touchEvent.mTouchId = event.tfinger.touchID;
			touchEvent.mFingerId = event.tfinger.fingerID;
			touchEvent.mPosition = glm::vec2{ event.tfinger.x, event.tfinger.y };
			touchEvent.mPressure = event.tfinger.pressure;
			dispatcher.triggerEvent(&touchEvent);
            break;
		}
		case SDL_EVENT_FINGER_MOTION: {
			TouchMotion touchEvent;
			touchEvent.mTouchId = event.tfinger.touchID;
			touchEvent.mFingerId = event.tfinger.fingerID;
			touchEvent.mPosition = glm::vec2{ event.tfinger.x, event.tfinger.y };
			touchEvent.mPressure = event.tfinger.pressure;
			touchEvent.mMotion = glm::vec2{ event.tfinger.dx, event.tfinger.dy };
			dispatcher.triggerEvent(&touchEvent);
            break;
		}
		case SDL_EVENT_FINGER_UP: {
			TouchUp touchEvent;
			touchEvent.mTouchId = event.tfinger.touchID;
			touchEvent.mFingerId = event.tfinger.fingerID;
			touchEvent.mPosition = glm::vec2{ event.tfinger.x, event.tfinger.y };
			touchEvent.mPressure = event.tfinger.pressure;
			dispatcher.triggerEvent(&touchEvent);
            break;
		}
		case SDL_EVENT_TEXT_INPUT: {
			TextAction textAction;
			// Text input is separate from raw key presses so IME/composed text still works.
			textAction.mText = event.text.text;
			dispatcher.triggerEvent(&textAction);
			break;
		}
		case SDL_EVENT_KEY_DOWN: {
			if (event.key.scancode == SDL_SCANCODE_BACKSPACE) {
				// Special backspace text action
				TextAction textAction;
				textAction.mText = "\b";
				dispatcher.triggerEvent(&textAction);
			}
			KeyAction keyAction;
			keyAction.mKey = event.key.key;
			keyAction.mMod = event.key.mod;
			keyAction.mDown = true;
			dispatcher.triggerEvent(&keyAction);
			break;
		}
		case SDL_EVENT_KEY_UP: {
			KeyAction keyAction;
			keyAction.mKey = event.key.key;
			keyAction.mMod = event.key.mod;
			keyAction.mDown = false;
			dispatcher.triggerEvent(&keyAction);
			break;
		}
		default:
			break;
		}
	}

	// Trigger main loop event
	onAppLoop();

	auto& graph = renderer.graph();
	// Screens submit work into the render graph during onAppLoop(); the graph is consumed
	// and then cleared once per frame.
	graph.render();
	graph.reset();
}


void App::clearWindows() {
	mWindows.clear();
}
