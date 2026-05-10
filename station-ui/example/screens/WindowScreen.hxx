#pragma once

#include <ui/container/CardContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/WindowContainer.hxx>
#include <ui/Control.hxx>
#include <ui/Screen.hxx>
#include <Color.hxx>

// Demonstrates WindowContainer: one child acts like a title bar, the other is the content.
using WindowScreen = sui::Screen::with<[] {
	return sui::Control.of(sui::RootContainer).with<[] {
		return sui::Control.of(sui::WindowContainer).with<[] {
			return sui::Control.of(sui::MarginContainer.margin<glm::vec4{5.0f}>()).with<[] {
				return sui::Control.of(sui::Label.text<"Window">().color<Colors::BLACK>());
			}>();
		}>().with<[] {
			return sui::Control.of(sui::CardContainer.color<Colors::GRAY>()).with<[] {
				return sui::Control.of(sui::Label.text<"Content">().color<Colors::BLACK>());
			}>();
		}>();
	}>();
}>;
