#pragma once

#include <ui/Screen.hxx>
#include <ui/common/Icon.hxx>
#include <ui/common/Label.hxx>
#include <ui/common/Spinner.hxx>
#include <ui/common/Spacer.hxx>
#include <ui/container/CenterContainer.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MinimumContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/ShrinkContainer.hxx>
#include <ui/container/VContainer.hxx>

using namespace sui;

// Tiny state object kept here mostly to show the pattern used by more complex screens.
struct LoadingScreenImpl {
	void load_completed() {
	}
};
static inline LoadingScreenImpl gLoadingState;

// Simple loading layout: spinner on top, icon + text centered underneath.
using LoadingScreen = Screen::of<&gLoadingState>::with<[] {
	return Control.of(RootContainer).with<[] {
			return Control.of(VContainer).with<[] {
				return Control.of(Spinner.color<Colors::BLACK>());
			}>().with<[] {
				return Control.of(CenterContainer).with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(Icon.icon<Icons::GEAR>().color<Colors::BLACK>());
					}>().with<[] {
						return Control.of(Spacer.space<glm::vec2{5.0f}>());
					}>().with<[] {
						return Control.of(Label.text<"Loading dashboard...">().color<Colors::BLACK>());
					}>();
				}>();
			}>();
	}>();
}>;
