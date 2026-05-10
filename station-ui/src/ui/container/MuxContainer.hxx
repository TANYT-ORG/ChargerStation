#pragma once

#include <ui/Bind.hxx>
#include <util/poof.hxx>

namespace sui {
	// A container that forwards events to only 1 of N children depending on the bound variable
	template<typename member_t = Member>
	struct MuxContainerImpl {
		using member_type = member_t;

		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<MuxContainerImpl<new_member_t>>();
		}

		decltype(auto) getValue(auto& state) {
			// If the type is an enum, use the underlying type (usually int, but could be diff) otherwise just use the type normally.
			using int_like_t = std::invoke_result_t<decltype([] {
				if constexpr (std::is_enum_v<typename member_type::value_type>) {
					return std::underlying_type_t<typename member_type::value_type>{};
				} else {
					return typename member_type::value_type{};
				}
			})>;

			return static_cast<int_like_t>(member_type::get(state));
		}

		void on(auto* event, auto& state, auto& lyt, auto& wrapper) {
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				if (cell_t::index == member_type::get(state)) {
					cell.control().on(event, state);
				}
			});
		}
	};
	static constexpr MuxContainerImpl MuxContainer;
}