#pragma once

#include <ui/common/TextBox.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/Control.hxx>
#include <ui/Screen.hxx>

using namespace sui;

struct WebsiteState {
	int mScreen = 0;
};

// Shows a very small page-switching flow with SwitchContainer.
using WebsiteScreen = Screen::state<WebsiteState>::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(SwitchContainer.uses<&WebsiteState::mScreen>()).with<[] {
			return Control.of(VContainer).with<[] {
				return Control.of(Spacer);
			}>().with<[] {
				return Control.of(TextBox.text_size<96.0f>().text<"Software should be an...">().color<Colors::WHITE>());
			}>().with<[] {
				return Control.of(Spacer);
			}>();
		}>();
	}>();
}>;
