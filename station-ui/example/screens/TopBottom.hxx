#pragma once

#include <ui/common/Label.hxx>
#include <ui/container/CenterContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/Screen.hxx>

using namespace sui;

// Demonstrates the default behavior of VContainer: children stack vertically.
using TopBottom = Screen::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(VContainer).with<[] {
			return Control.of(CenterContainer).with<[]() {
				return Control.of(Label.text<"TOP">().color<Colors::BLACK>().text_size<48.0f>());
			}>();
		}>().with<[] {
			return Control.of(CenterContainer).with<[] {
				return Control.of(Label.text<"BOTTOM">().color<Colors::BLACK>().text_size<48.0f>());
			}>();
		}>();
	}>();
}>;

