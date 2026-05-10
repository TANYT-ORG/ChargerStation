#pragma once

#include <web/Websocket.hxx>
#include <App.hxx>

// Entry point for the full dashboard application.
// This is a normal App subclass: startup work happens in onAppStart() and per-frame
// UI/render work happens in onAppLoop().
struct DashboardApp : public sui::App {
	void onAppStart() override;
	void onAppLoop() override;
	void requestUserSession();
	void requestUserInfo();
	void logout();

	std::optional<sui::Websocket> mBackendSocket{};
};
