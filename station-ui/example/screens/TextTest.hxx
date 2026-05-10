#pragma once

#include <ui/container/RootContainer.hxx>
#include <ui/input/LineInput.hxx>
#include <ui/Control.hxx>
#include <ui/Screen.hxx>

#include <string>

// Minimal example showing how LineInput binds to a std::string in screen state.
struct TextTestState {
	std::string mInput{};
};

using TextTest = Screen::state<TextTestState>::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(LineInput.color<Colors::BLACK>().uses<&TextTestState::mInput>());
	}>();
}>;
