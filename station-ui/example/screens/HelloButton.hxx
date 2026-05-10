#pragma once

#include <ui/container/RootContainer.hxx>
#include <ui/pressable/Button.hxx>
#include <ui/pressable/TextButton.hxx>
#include <ui/Screen.hxx>

using namespace sui;

// Pulling a child control into its own constexpr lambda is optional, but it makes it easy
// to reuse the same control tree in multiple places.
static constexpr auto TheButton = [] { return Control.of(TextButton.text<"Hello, World">()); };

using HelloButton = Screen::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(MarginContainer.margin<glm::vec4{20.0f}>()).with<TheButton>();
	}>();
}>;
