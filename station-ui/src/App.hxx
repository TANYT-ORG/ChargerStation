/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "platform/Window.hxx"
#include "platform/Platform.hxx"
#include "util/assert.hxx"
#include "util/TypeStorage.hxx"

#include <functional>
#include <vector>
#include <optional>
#include <stack>

#ifndef SUI_PLATFORM_ANDROID
// Some systems need a second initialization step after the App object exists.
// This concept lets App call init() only for types that actually define it.
template <typename type_t>
concept uses_late_init = requires(type_t t) {
	{ t.init() } -> std::same_as<void>;
};
#endif

namespace sui {
	struct App;
	struct IAssetLoader;
	struct Renderer;
	struct FontManager;

	template<typename... service_t>
	struct AppBase {
		// TypeStorage is a compile-time "tuple indexed by type" helper.
		// AppBase is currently a tiny wrapper around that idea.
		using storage_type = TypeStorage<service_t...>;

		template<typename query_t>
		constexpr decltype(auto) get() {
			return mStorage.forEach([]<typename type_t>(const type_t& val) {
				if constexpr (std::is_base_of_v<query_t, type_t>) {
					return true;
				}
				return false;
			});
		}
	private:
		storage_type mStorage{};
	};

	struct App {
		template <typename instance_t>
		decltype(auto) get() const {
			// Systems are stored in per-type static optionals. We assert here so callers
			// fail loudly instead of dereferencing an empty optional later.
			auto& value = storage<instance_t>();
			ASSERT(value.has_value());
			return value.value();
		}
		template <typename instance_t>
		decltype(auto) has() const {
			auto& value = storage<instance_t>();
			return value.has_value();
		}

		static App& inst();

		App();
		virtual ~App();

		Platform& getPlatform() { return mPlatform; }
		[[nodiscard]] const Platform& getPlatform() const { return mPlatform; }

		Window& createWindow(int width, int height, std::string_view title);

		virtual void onAppStart() {}
		virtual void onAppLoop() {}

		int run();
		void loop();

		IAssetLoader* getAssetLoader() { return mAssetLoader.get(); }
		[[nodiscard]] const IAssetLoader* getAssetLoader() const { return mAssetLoader.get(); }

		[[nodiscard]] Window& getMainWindow() const { return mMainWindow; }
		[[nodiscard]] const std::vector<Window>& getWindows() const { return mWindows; }
		[[nodiscard]] std::vector<Window>& getWindows() { return mWindows; }
		void clearWindows();
	private:
		Platform mPlatform{};
		std::vector<Window> mWindows;
	protected:
		// The main app window
		Window& mMainWindow;
		// The app asset loader
		std::unique_ptr<IAssetLoader> mAssetLoader;

		static inline std::stack<std::function<void()>> gDestroyCallbacks;
		template<typename system_t, typename... args_t>
		void registerSystem(args_t&&... args) const {
			// Each system type gets exactly one storage slot. emplace() constructs it in place.
			auto& value = storage<system_t>();
			value.emplace(std::forward<args_t>(args)...);
			gDestroyCallbacks.emplace([&](){
				destroySystem<system_t>();
			});
		}
		template<typename system_t>
		void destroySystem() const {
			auto& value = storage<system_t>();
			value.reset();
		}
		template<typename system_t>
		void initSystem() const {
			auto& system = get<system_t>();
#ifdef SUI_PLATFORM_ANDROID
            system.init();
#else
			// This branch is compile-time: if the type has no init() member, the call vanishes.
			if constexpr (uses_late_init<system_t>)
				system.init();
#endif
		}
		template <typename system_t>
		std::optional<system_t>& storage() const {
			// A function-local static gives every requested type_t its own global-like slot
			// without needing a giant registry map or dynamic casts.
			static std::optional<system_t> storage{};
			return storage;
		}
	};
}

#define APP_ENTRY(AppType) int main() { \
	AppType app; \
	return app.run(); \
}
