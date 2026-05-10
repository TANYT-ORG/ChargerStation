/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <ui/Control.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/pressable/TextButton.hxx>

namespace sui {
	template<auto index_v, typename member_t = Member>
	struct NavButtonHandler {
		using member_type = member_t;
		static void on(ButtonPressed* event, auto& screen, auto& layout, auto& wrapper) {
			member_type::set(screen, index_v);
		}
	};

	template<fixed_string item, auto index_v, typename member_t = Member>
	static constexpr auto NavBarItem = [] {
		return Control.of(MarginContainer.margin<glm::vec4{3.0f}>())
		.with<[] {
			return Control.of(TextButton
			.margin<glm::vec4{3.0f, 12.0f, 3.0f, 12.0f}>()
			.text<item>()
			.template text_size<18.0f>()
			.template that<Binds::handler<NavButtonHandler<index_v, member_t>>>());
		}>();
	};

	static constexpr auto NavBarBase = [] { return Control.of(HContainer); };

	template<auto current_v = NavBarBase, auto index_v = 0, typename member_t = Member, fixed_string item_v = "", fixed_string... items_v>
	struct NavBarItemBuilder {
		using current_type = std::invoke_result_t<decltype(current_v)>;
		using next_type = NavBarItemBuilder<[] { return sui::poof<current_type>().template with<NavBarItem<item_v, index_v, member_t>>(); }, index_v + 1, member_t, items_v...>;

		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return NavBarItemBuilder<current_v, index_v, new_member_t, item_v, items_v...>{};
		}

		consteval decltype(auto) build() const {
			return sui::poof<next_type>().build();
		}
	};

	template<auto current_v, auto index_v, typename member_t, fixed_string item_v>
	struct NavBarItemBuilder<current_v, index_v, member_t, item_v> {
		using current_type = std::invoke_result_t<decltype(current_v)>;

		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return NavBarItemBuilder<current_v, index_v, new_member_t, item_v>{};
		}

		consteval decltype(auto) build() const {
			return sui::poof<current_type>().template with<NavBarItem<item_v, index_v, member_t>>();
		}
	};

	template<fixed_string... items_v>
	static constexpr NavBarItemBuilder<NavBarBase, 0, Member, items_v...> NavBar;
}