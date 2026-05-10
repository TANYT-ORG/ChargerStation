/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Toolbar.hxx"

#include "../util/assert.hxx"

using namespace sui;

void ToolbarAction::onClick(const std::function<void()>& callback) {
	mCallback = callback;
}

void ToolbarAction::clicked() const {
	ASSERT(mCallback != nullptr, "Why is this an action if you're not going to set a callback?");
	mCallback();
}

ToolbarAction& ToolbarMenu::addAction(std::string_view name) {
	return *static_cast<ToolbarAction*>(mItems.emplace_back(std::make_unique<ToolbarAction>(name)).get());
}

ToolbarMenu& ToolbarMenu::addMenu(std::string_view name) {
	return *static_cast<ToolbarMenu*>(mItems.emplace_back(std::make_unique<ToolbarMenu>(name)).get());
}
