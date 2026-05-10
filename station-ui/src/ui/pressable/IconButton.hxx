#pragma once

#include <ui/common/Icon.hxx>
#include <ui/Control.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/pressable/Button.hxx>

#include <util/poof.hxx>

namespace sui {
	// This is a good example of how to make a builder for a composed control

	template<
		Icons icon_v = Icons::QUESTION,
		consteval_float icon_size_v = 16.0f,
		glm::vec4 margin_v = glm::vec4{6.0f},
		auto color_v = Colors::WHITE,
		Color icon_color_v = Colors::WHITE,
		typename bind_t = Bind
	>
	static constexpr auto IconButtonImpl = Control.of(Button.color<color_v>().template that<bind_t>()).template with<[] {
			return Control.of(MarginContainer.margin<margin_v>()).template with<[] {
				return Control.of(Icon.icon<icon_v>().template icon_size<icon_size_v>().template color<icon_color_v>());
			}>();
		}>();

	template<
		Icons icon_v = Icons::QUESTION,
		consteval_float icon_size_v = 16.0f,
		glm::vec4 margin_v = glm::vec4{6.0f},
		auto color_v = Colors::WHITE,
		Color icon_color_v = Colors::WHITE,
		typename bind_t = Bind
	>
	struct IconButtonBuilder {
		template<Icons new_icon_v>
		consteval decltype(auto) icon() const {
			return sui::poof<IconButtonBuilder<new_icon_v, icon_size_v, margin_v, color_v, icon_color_v, bind_t>>();
		}
		template<consteval_float new_icon_size_v>
		consteval decltype(auto) icon_size() const {
			return sui::poof<IconButtonBuilder<icon_v, new_icon_size_v, margin_v, color_v, icon_color_v, bind_t>>();
		}
		template<glm::vec4 new_margin_v>
		consteval decltype(auto) margin() const {
			return sui::poof<IconButtonBuilder<icon_v, icon_size_v, new_margin_v, color_v, icon_color_v, bind_t>>();
		}
		template<Color new_color_v>
		consteval decltype(auto) color() const {
			return sui::poof<IconButtonBuilder<icon_v, icon_size_v, margin_v, new_color_v, icon_color_v, bind_t>>();
		}
		template<Color new_icon_color_v>
		consteval decltype(auto) icon_color() const {
			return sui::poof<IconButtonBuilder<icon_v, icon_size_v, margin_v, color_v, new_icon_color_v, bind_t>>();
		}
		template<typename new_bind_t>
		consteval decltype(auto) that() const {
			return sui::poof<IconButtonBuilder<icon_v, icon_size_v, margin_v, color_v, icon_color_v, new_bind_t>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<IconButtonBuilder<icon_v, icon_size_v, margin_v, color_v, icon_color_v, typename Bind::template fn<new_bind_v>>>();
		}

		[[nodiscard]] consteval decltype(auto) build() const {
			return IconButtonImpl<icon_v, icon_size_v, margin_v, color_v, icon_color_v, bind_t>;
		}
	};
	static constexpr IconButtonBuilder<> IconButton;
}
