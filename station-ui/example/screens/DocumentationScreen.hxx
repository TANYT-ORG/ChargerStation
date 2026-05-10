#pragma once

#include <ui/Screen.hxx>
#include <ui/Control.hxx>
#include <ui/common/TextBox.hxx>
#include <ui/common/Label.hxx>
#include <ui/container/CenterContainer.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/ScrollContainer.hxx>
#include <ui/container/ShrinkContainer.hxx>
#include <ui/container/SwitchContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/navigation/NavBar.hxx>
#include <ui/navigation/NavLayout.hxx>
#include <ui/pressable/Button.hxx>

#include <spdlog/spdlog.h>

using namespace sui;

// State for the documentation/demo screen. The screen itself is static, so mutable view
// state such as the selected tab or scroll position lives in a separate struct.
struct DocsScreenState {
	void openPressed() {
		spdlog::info("Pressed!");
	}

	void treeSelected(auto& treeItem) {
		spdlog::info("Selected item: {}", treeItem.name());
	}

	int mTab = 0;
	int mTreePage = 0;
	float mScrollShi{};
};
static inline DocsScreenState gDocsState;

static constexpr auto HomePage = [] {
	return Control.of(VContainer).cells<Shrink>().with<[] {
		return Control.of(Label.text<"Welcome">().text_size<32.0f>().color<Colors::BLACK>());
	}>().with<[] {
		return Control.of(Label.text<"This little app will show u all about using this UI system.">().color<Colors::BLACK>());
	}>();
};

static constexpr auto ControlsPage = [] {
	// ScrollContainer stores its scroll offset in DocsScreenState::mScrollShi.
	return Control.of(ScrollContainer.uses<&DocsScreenState::mScrollShi>()).with<[] {
		return Control.of(VContainer).with<[] {
			return Control.of(ShrinkContainer.shrink_x<false>()).with<[] {
				return Control.of(VContainer).with<[] {
					return Control.of(Label.text<"Control Gallery">().color<Colors::BLACK>());
				}>().with<[] {
					return Control.of(TextBox.text<"Here you'll find every control and how to use it. Click on a control to learn more about it!">().color<Colors::BLACK>());
				}>();
			}>();
		}>().with<[] {
			return Control.of(HContainer).with<[] {
				return Control.of(Label.text<"Button">().color<Colors::BLACK>());
			}>().with<[] {
				return Control.of(Button);
			}>();
		}>();
	}>();
};

static constexpr auto SideBar = [] {
	return Control.of(MarginContainer.margin<glm::vec4{16.0f}>()).with<[] {
		return Control.of(VContainer).cells<Shrink>().with<[] {
			return Control.of(TextButton.text<"Introduction">());
		}>().with<[] {
			return Control.of(TextButton.text<"Understanding SUI">());
		}>().with<[] {
			return Control.of(TextButton.text<"Building SUI">());
		}>().with<[] {
			return Control.of(TextButton.text<"Creating a Control">());
		}>().with<[] {
			return Control.of(TextButton.text<"Bindables and reactivity">());
		}>();
	}>();
};

using DocumentationScreen = Screen::state<&gDocsState>::with<[] {
	// DocumentationScreen combines a nav bar, a sidebar, and a page switcher into one
	// top-level screen tree.
	return Control.of(RootContainer).with<[] {
		return Control.of(VContainer).with<Shrink, [] {
			return Control.of(NavBar<"Home", "Controls", "About">.uses<&DocsScreenState::mTab>());
		}>().with<[] {
			return Control.of(HContainer).with<Shrink, SideBar>().with<[] {
				return Control.of(SwitchContainer.uses<&DocsScreenState::mTab>())
				.with<HomePage>().with<ControlsPage>();
			}>();
		}>();
	}>();
}>;
