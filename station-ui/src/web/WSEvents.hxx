#pragma once

#include <event/Event.hxx>

#include <glaze/glaze.hpp>

namespace sui {
	struct Websocket;

	struct WSConnectedEvent : public Event<WSConnectedEvent> {
		Websocket* mWS = nullptr;

		WSConnectedEvent() = default;
		explicit WSConnectedEvent(Websocket* ws) : mWS{ ws } {}
	};
	struct WSActionEvent : public Event<WSActionEvent> {
		std::string mAction{};
		glz::generic mData;
		Websocket* mWS = nullptr;

		WSActionEvent() = default;
		WSActionEvent(const std::string_view action, glz::generic data, Websocket* ws) : mAction{ action }, mData{ std::move(data) }, mWS{ ws } {}
	};
}