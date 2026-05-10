#pragma once

#include <ui/common/Label.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/Screen.hxx>
#include <ui/container/CenterContainer.hxx>

using namespace sui;

// Horizontal counterpart to TopBottom: HContainer arranges children left-to-right.
using LeftRight = Screen::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.mixin(CenterContainer).of(HContainer).with<[] {
			return Control.of(Label.text<"LEFT">().color<Colors::BLACK>().text_size<48.0f>());
		}>().with<[] {
			return Control.of(Label.text<"RIGHT">().color<Colors::BLACK>().text_size<48.0f>());
		}>();
	}>();
}>;
