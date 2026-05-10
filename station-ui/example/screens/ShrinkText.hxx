#pragma once

#include <ui/common/Label.hxx>
#include <ui/container/CenterContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/Screen.hxx>

using namespace sui;
using namespace sdu;

// Demonstrates the Shrink cell property, which tells a container to keep a child at its
// natural size instead of stretching it to fill the available axis.
using ShrinkTest = Screen::with<[] {
	return Control.of(RootContainer).with<[] {
		return Control.of(VContainer).with<Shrink, [] {
			return Control.of(Label.text<"Sticky to top">());
		}>().with<[] {
			return Control.of(HContainer).with<[] {
				return Control.of(Label.text<"Sticky to left">());
			}>().with<Shrink, [] {
				return Control.of(CenterContainer).with<[] {
					return Control.of(Label.text<"Sticky to right">());
				}>();
			}>();
		}>();
	}>();
}>;
