#pragma once

#include <event/Dispatcher.hxx>
#include <util/assert.hxx>
#include <util/string_like.hxx>
#include <web/WSEvents.hxx>
#include <App.hxx>

#ifdef SUI_PLATFORM_WEB
#include <emscripten/websocket.h>
#else
#include <ixwebsocket/IXNetSystem.h>
#include <ixwebsocket/IXWebSocket.h>
#endif
#include <glaze/glaze.hpp>

#include <string_view>

namespace sui {
	struct Websocket {


		explicit Websocket(const std::string_view url = "ws://localhost:8765") : mUrl{ url }, mError{ false } {
#ifdef SUI_PLATFORM_WEB
			ASSERT(emscripten_websocket_is_supported(), "websocket is not supported");
			EmscriptenWebSocketCreateAttributes attr;
			emscripten_websocket_init_create_attributes(&attr);

			attr.url = url.data();
			attr.protocols = NULL;
			attr.createOnMainThread = EM_TRUE;

			mWS = emscripten_websocket_new(&attr);

			emscripten_websocket_set_onerror_callback(mWS, this, [](int eventType, const EmscriptenWebSocketErrorEvent* e, void* socket) -> EM_BOOL {
				auto* self = static_cast<Websocket*>(socket);
				self->mError = true;
				return true;
			});
			emscripten_websocket_set_onmessage_callback(mWS, this, [](int eventType, const EmscriptenWebSocketMessageEvent* e, void* socket) -> EM_BOOL {
				spdlog::info("Websocket message received!");
				auto* self = static_cast<Websocket*>(socket);
				self->handleRaw(e->data, e->numBytes);
				return true;
			});
			emscripten_websocket_set_onclose_callback(mWS, this, [](int eventType, const EmscriptenWebSocketCloseEvent* e, void* socket) -> EM_BOOL {
				auto* self = static_cast<Websocket*>(socket);
				return true;
			});
			emscripten_websocket_set_onopen_callback(mWS, this, [](int eventType, const EmscriptenWebSocketOpenEvent* e, void* socket) -> EM_BOOL {
				auto* self = static_cast<Websocket*>(socket);
				spdlog::info("Websocket connected!");
				self->mConnected = true;
				if (self->mOpenHandler) {
					self->mOpenHandler();
				}
				WSConnectedEvent event{ self };
				auto& dispatcher = App::inst().get<Dispatcher>();
				dispatcher.triggerEvent(&event);
				return true;
			});
#else
			ix::initNetSystem();
			mWS.setUrl(url.data());

			mWS.setOnMessageCallback([&](const ix::WebSocketMessagePtr& msg) {
				if (ix::WebSocketMessageType::Open == msg->type) {
					spdlog::info("Websocket connected!");
					mConnected = true;
					if (mOpenHandler) {
						mOpenHandler();
					}
					WSConnectedEvent event{ this };
					auto& dispatcher = App::inst().get<Dispatcher>();
					dispatcher.triggerEvent(&event);
				} else if (ix::WebSocketMessageType::Message == msg->type) {
					spdlog::info("Websocket message received!");
					handle(msg->str);
					return true;
				}
				return true;
			});

			mWS.start();
#endif
		}

		void send(const std::string_view msg) {
			spdlog::info("Sending ws message: {}", msg);
			if (not mConnected) {
				spdlog::warn("Dropping ws message, not connected yet!");
				return;
			}
			if (mError) {
				spdlog::warn("Cancelling ws message, mError is true!");
				return;
			}
#ifdef SUI_PLATFORM_WEB
			emscripten_websocket_send_utf8_text(mWS, msg.data());
#else
			mWS.send(std::string{ msg });
#endif
		}
		template<typename json_t> requires (not sui::StringLike<json_t>)
		void send(const json_t& serializable) {
			const std::string json = glz::write_json<json_t>(serializable).value_or(R"({"a":"err", "d":{"m": "glz: Failed to serialize type"}})");
			send(json);
		}
		template<fixed_string name_v>
		void send_action(const glz::generic& data = {}) {
			glz::generic json;
			json["a"] = name_v;
			if (not data.empty()) {
				json["d"] = data;
			}
			send(json.dump().value_or(R"({"a":"err", "d":{"m": "glz: Failed to serialize generic json"}})"));
		}

		void handleRaw(const uint8_t* data, const size_t len) {
			return handle(std::string_view{ reinterpret_cast<const char*>(data), len });
		}
		void handle(const std::string& msg) {
			handle(std::string_view{ msg });
		}
		void handle(const std::string_view msg) {
			spdlog::info("Received msg: {}", msg);
			if (mError) {
				spdlog::warn("Cancelling ws message handling, mError is true!");
				return;
			}
			glz::generic json;
			if (not glz::read_json(json, msg)) {
				spdlog::info("Handling json msg");
				handle(json);
			}
		}
		void handle(const glz::generic& data) {
			if (not data.contains("a")) {
				spdlog::warn("WS message has no action");
				return;
			}

			const auto action = data["a"].as<std::string_view>();
			if (not data.contains("d")) {
				handleAction(action);
			} else {
				auto obj = data["d"].get_object();
				handleAction(action, obj);
			}
		}

		void handleAction(const std::string_view action) {
			spdlog::info("Handling action {} without data", action);
			auto& dispatcher = App::inst().get<Dispatcher>();
			WSActionEvent event{ action, {}, this };
			dispatcher.triggerEvent(&event);
			if (not mVoidHandlers.contains(action)) {
				spdlog::warn("No handler for WS action: {}", action);
				return;
			}
			const auto& handler = mVoidHandlers.at(action);
			handler();
		}
		void handleAction(const std::string_view action, const glz::generic& data) {
			spdlog::info("Handling action {} with data {}", action, data.dump().value_or("err"));
			auto& dispatcher = App::inst().get<Dispatcher>();
			WSActionEvent event{ action, data.get_object(), this };
			// Idk this just makes it a normal object again, no clue why its an array...
			// something to do with reference copies? idk
			if (event.mData.is_array())
				event.mData = event.mData[0];
			dispatcher.triggerEvent(&event);
			if (not mHandlers.contains(action)) {
				spdlog::warn("No handler for WS action: {}", action);
				return;
			}
			const auto& handler = mHandlers.at(action);
			handler(data);
		}

		std::string mUrl{};
#ifdef SUI_PLATFORM_WEB
		EMSCRIPTEN_WEBSOCKET_T mWS{};
#else
		ix::WebSocket mWS{};
#endif
		bool mConnected : 1 = false;
		bool mError : 1 = false;
		std::unordered_map<std::string_view, std::function<void(const glz::generic&)>> mHandlers{};
		std::unordered_map<std::string_view, std::function<void(void)>> mVoidHandlers{};
		std::function<void()> mOpenHandler{};

		template<fixed_string action_v, typename param_t = void, typename F>
		void listen(F&& handler) {
			if constexpr (std::is_same_v<param_t, void>) {
				mVoidHandlers.emplace(action_v, std::function<void()>(std::forward<F>(handler)));
			} else {
				mHandlers.emplace(action_v, std::function<void(param_t)>(std::forward<F>(handler)));
			}
		}

		void opened(auto&& handler) {
			mOpenHandler = std::forward<decltype(handler)>(handler);
		}
	};
}