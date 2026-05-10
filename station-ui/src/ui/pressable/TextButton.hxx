/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <ui/common/Label.hxx>
#include <ui/Control.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/pressable/Button.hxx>

#include <util/poof.hxx>

namespace sui {
	// This is a good example of how to make a builder for a composed control

	// We have this big template here. Imagine this is a struct, it just exists in the compiler and not the program
	// itself.
	template<
		fixed_string text_v = "",
		consteval_float text_size_v = 16.0f,
		glm::vec4 margin_v = glm::vec4{6.0f},
		Color color_v = Colors::LIGHT_BLUE,
		Color text_color_v = Colors::WHITE,
		typename bind_t = Bind
	>
	// You can create controls by combining other controls
	static constexpr auto TextButtonImpl = Control.of(Button.color<color_v>().template that<bind_t>()).template with<[] {
			return Control.of(MarginContainer.margin<margin_v>()).template with<[] {
				return Control.of(Label.text<text_v>().template text_size<text_size_v>().template color<text_color_v>());
			}>();
		}>();
	// Literally a TextButton is a Button with a Label. Look! ^ that's how it's defined!!

	// But we still want to having those nice functions to change it's settings
	template<
		fixed_string text_v = "",
		consteval_float text_size_v = 16.0f,
		glm::vec4 margin_v = glm::vec4{6.0f},
		Color color_v = Colors::LIGHT_BLUE,
		Color text_color_v = Colors::WHITE,
		typename bind_t = Bind
	>
	// So, we create a "Builder" struct I guess? Stupid name, but it get's the job done.
	struct TextButtonBuilder {
		// Add whatever consteval functions you need!
		template<fixed_string new_text_v>
		consteval decltype(auto) text() const {
			return sui::poof<TextButtonBuilder<new_text_v, text_size_v, margin_v, color_v, text_color_v, bind_t>>();
		}
		template<consteval_float new_text_size_v>
		consteval decltype(auto) text_size() const {
			return sui::poof<TextButtonBuilder<text_v, new_text_size_v, margin_v, color_v, text_color_v, bind_t>>();
		}
		template<Color new_text_color_v>
		consteval decltype(auto) text_color() const {
			return sui::poof<TextButtonBuilder<text_v, text_size_v, margin_v, color_v, new_text_color_v, bind_t>>();
		}
		template<glm::vec4 new_margin_v>
		consteval decltype(auto) margin() const {
			return sui::poof<TextButtonBuilder<text_v, text_size_v, new_margin_v, color_v, text_color_v, bind_t>>();
		}
		template<Color new_color_v>
		consteval decltype(auto) color() const {
			return sui::poof<TextButtonBuilder<text_v, text_size_v, margin_v, new_color_v, text_color_v, bind_t>>();
		}
		template<typename new_bind_t>
		consteval decltype(auto) that() const {
			return sui::poof<TextButtonBuilder<text_v, text_size_v, margin_v, color_v, text_color_v, new_bind_t>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<TextButtonBuilder<text_v, text_size_v, margin_v, color_v, text_color_v, typename Bind::template fn<new_bind_v>>>();
		}

		// Finally, you add a "build" function that returns the implementation.
		[[nodiscard]] consteval decltype(auto) build() const {
			return TextButtonImpl<text_v, text_size_v, margin_v, color_v, text_color_v, bind_t>;
		}
	};
	// And you define a builder for the control itself
	static constexpr TextButtonBuilder<> TextButton;
}
