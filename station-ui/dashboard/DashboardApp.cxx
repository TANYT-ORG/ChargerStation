#include "DashboardApp.hxx"

#include "Dashboard/Common.hxx"
#include "DashboardScreen.hxx"

#include <ui/container/HContainer.hxx>
#include <ui/container/OptionalContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/common/FormatLabel.hxx>
#include <ui/Screen.hxx>
#include <web/Fetch.hxx>

#ifdef SUI_PLATFORM_WEB
#include <emscripten.h>
#else
#include <cstdlib>
#endif

using namespace sui;

static DashboardApp* gDashboardApp = nullptr;

#ifdef SUI_PLATFORM_WEB
EM_JS(char*, dashboard_local_storage_item, (const char* key), {
	const value = globalThis.localStorage ? globalThis.localStorage.getItem(UTF8ToString(key)) : "";
	return stringToNewUTF8(value || "");
});

EM_JS(void, dashboard_redirect_logout, (const char* token), {
	const wst = UTF8ToString(token);
	if (globalThis.localStorage) {
		globalThis.localStorage.removeItem("email");
		globalThis.localStorage.removeItem("name");
		globalThis.localStorage.removeItem("sessionId");
	}

	const suffix = wst ? `?wst=${encodeURIComponent(wst)}` : "";
	globalThis.location.href = `/logout${suffix}`;
});
#endif

static std::string dashboardLocalStorageItem(const char* key) {
#ifdef SUI_PLATFORM_WEB
	char* raw = dashboard_local_storage_item(key);
	std::string value = raw ? raw : "";
	free(raw);
	return value;
#else
	(void)key;
	return {};
#endif
}

void DashboardApp::onAppStart() {
	gDashboardApp = this;

	// The dashboard tries to connect to the station backend once at startup.
	mBackendSocket.emplace("wss://stationengine.citlab.org/wss");
	//mBackendSocket.emplace("ws://127.0.0.1:8765");
	mBackendSocket->opened([&] {
		// Register message listeners after the socket is open, then send a simple ping
		// so the log shows whether the backend is reachable.
		mBackendSocket->listen<"pong">([] {
			spdlog::info("Pong received! Backend connected!");
		});
		mBackendSocket->listen<"config.icecast_url", glz::generic>([](const glz::generic& data) {
			if (data.contains("url")) {
				gConfigState.mIcecastUrl = data["url"].get_string();
			}
		});
		mBackendSocket->listen<"config.user_group_state", glz::generic>([](const glz::generic& data) {
			applyUserGroupState(gConfigState, data);
		});
		mBackendSocket->listen<"config.group.updated", glz::generic>([](const glz::generic& data) {
			applyGroupUpdate(gConfigState, data);
		});
		mBackendSocket->listen<"auth.user", glz::generic>([](const glz::generic& data) {
			if (data.contains("name")) {
				gUserSession.mUserName = data["name"].get_string();
			}
			if (data.contains("email")) {
				gUserSession.mEmail = data["email"].get_string();
			}
		});
		mBackendSocket->send_action<"ping">();
		requestUserSession();
		requestIcecastUrl(&mBackendSocket.value());
		requestUserGroupState(&mBackendSocket.value());
	});
}

void DashboardApp::requestUserSession() {
	static constexpr auto success = [](const auto& result) {
		glz::generic data;
		if (glz::read_json(data, result.text())) {
			spdlog::error("Failed to parse dashboard websocket token response: {}", result.text());
			return;
		}
		if (not data.contains("websocket_token")) {
			spdlog::error("Dashboard websocket token response had no websocket_token field.");
			return;
		}

		gUserSession.mWST = data["websocket_token"].get_string();
		if (gDashboardApp != nullptr) {
			gDashboardApp->requestUserInfo();
		}
	};

	static constexpr auto error = [](const auto& result) {
		spdlog::error("Failed to fetch dashboard websocket token: {}", result.text());
	};

	const auto email = dashboardLocalStorageItem("email");
	const auto name = dashboardLocalStorageItem("name");
	fetch.from("/api/dashboard/websocket-token", "GET")
		.header("X-Station-User-Email", email)
		.header("X-Station-User-Name", name)
		.template then<success>()
		.template err<error>()
		.perform();
}

void DashboardApp::requestUserInfo() {
	if (not mBackendSocket or gUserSession.mWST.empty()) {
		return;
	}

	glz::generic data;
	data["token"] = gUserSession.mWST;
	mBackendSocket->send_action<"auth.user.get">(data);
}

void DashboardApp::logout() {
#ifdef SUI_PLATFORM_WEB
	dashboard_redirect_logout(gUserSession.mWST.c_str());
#else
	spdlog::info("Logout requested; browser redirect is only available in web builds.");
#endif
}

struct DebugOverlayState {
	int mVisibleMask = 0;
	size_t mFPS = 0;
	double mDT = 0.0;

	union {
		// The unions let the overlay treat the same data either as a glm vector or as
		// individually bindable floats for FormatLabel.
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
static inline DebugOverlayState gDebugState{};

// These rows are plain reusable controls that read fields from gDebugState.
static constexpr auto FpsRow = Control.use<&gDebugState>().of(
	FormatLabel.format<"FPS: {}">()
		.uses<&DebugOverlayState::mFPS>()
		.align<AlignmentX::Left, AlignmentY::Center>()
);

static constexpr auto dTRow = Control.use<&gDebugState>().of(
	FormatLabel.format<"dT: {}">()
		.uses<&DebugOverlayState::mDT>()
		.align<AlignmentX::Left, AlignmentY::Center>()
);


static constexpr auto ScaleRow = Control.use<&gDebugState>().of(
	FormatLabel.format<"Scale: {},{}">()
		.uses<&DebugOverlayState::mScaleX, &DebugOverlayState::mScaleY>()
		.align<AlignmentX::Left, AlignmentY::Center>()
);

static constexpr auto SafeAreaRow = Control.use<&gDebugState>().of(
	FormatLabel.format<"SafeArea: ({},{}),({},{})">()
		.uses<
			&DebugOverlayState::mSafeAreaX,
			&DebugOverlayState::mSafeAreaY,
			&DebugOverlayState::mSafeAreaZ,
			&DebugOverlayState::mSafeAreaW
		>()
		.align<AlignmentX::Left, AlignmentY::Center>()
);

using DebugOverlay = Screen::state<&gDashState>::with<[] {
	// The overlay is a second screen rendered on top of DashboardScreen. OptionalContainer
	// removes rows entirely when the matching debug toggle is false.
	return Control.of(RootContainer).with<[] {
		return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
			return Control.of(HContainer).with<Shrink, [] {
				return Control.of(VContainer).cells<Shrink>().with<[] {
					return Control.of(OptionalContainer.uses<&DashboardState::mToggleFPS>()).with<[] {
						return FpsRow;
					}>();
				}>().with<[] {
					return Control.of(OptionalContainer.uses<&DashboardState::mToggleFPS>()).with<[] {
						return dTRow;
					}>();
				}>().with<[] {
					return Control.of(OptionalContainer.uses<&DashboardState::mToggleSafeArea>()).with<[] {
						return SafeAreaRow;
					}>();
				}>().with<[] {
					return Control.of(OptionalContainer.uses<&DashboardState::mToggleScaling>()).with<[] {
						return ScaleRow;
					}>();
				}>();
			}>();
		}>();
	}>();
}>;

decltype(auto) easeOutBack(auto x) {
	const auto c1 = 1.70158f;
	const auto c3 = c1 + 1.0f;

	return 1.0f + c3 * std::pow(x - 1.0f, 3.0f) + c1 * std::pow(x - 1.0f, 2.0f);
}

void DashboardApp::onAppLoop() {
	auto& renderer = get<Renderer>();
	gDebugState.mDT = renderer.getDeltaTime().count();

	// Drawing is a CPU-side command builder. It records draw calls for this frame
	// before they are submitted to the renderer's graph at the end.
	Drawing drawing{ renderer };

	if (gDashState.mUploadDialog or gDashState.mConfirmationDialog or gDashState.mMediaDialog or gDashState.mUserDialog) {
		// Prevent lag spikes from making animations jump
		gDashState.mPopupAnim += std::clamp(renderer.getDeltaTime().count(), 0.0, 1.0 / static_cast<double>(renderer.getFPS())) * 4.0f;
	} else {
		// popups just disappear bc of the optionalcontainer so :/
		// should make a thing to like not have this problem but idk rn
		gDashState.mPopupAnim = 0.0f;
	}
	const auto cv = std::clamp(gDashState.mPopupAnim, 0.0f, 1.0f);
	const auto ev = easeOutBack(cv);
	gDashState.mPopupScale.y = ev;
	gDashState.mPopupScale.x = ev;
	gDashState.mPopupPosition.x = std::lerp(drawing.getSafeRegion().size().x * 0.5f, 0.0f, ev);
	gDashState.mPopupPosition.y = std::lerp(drawing.getSafeRegion().size().y * 0.5f, 0.0f, ev);

	static DashboardScreen screen;
	screen.calcLayout(drawing);
	screen.draw(drawing);
	//drawing.draw<RectRounded>(glm::vec2{ 100.0f }, glm::vec2{ 200.0f }, 8.0f, Colors::GREEN);

	static DebugOverlay overlay;
	gDebugState.mFPS = drawing.getFPS();
	gDebugState.mScale = drawing.getRenderScale();
	gDebugState.mSafeArea = drawing.getSafeArea();
	overlay.calcLayout(drawing);
	overlay.draw(drawing);

	// submit() turns the collected drawing commands into one render pass targeting the display.
	drawing.submit(renderer.getDisplayTarget());
}

APP_ENTRY(DashboardApp);
