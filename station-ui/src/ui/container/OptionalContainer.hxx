#pragma once

#include <draw/units/Drawing.hxx>
#include <spatial/Layout.hxx>
#include <ui/Bind.hxx>
#include <util/poof.hxx>

#include <glm/glm.hpp>

namespace sui {
	template<auto member_v = nullptr, typename member_t = Member::var<member_v>>
	struct OptionalContainerImpl {
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<OptionalContainerImpl<new_member_v, new_member_t>>();
		}

		void calcLayout(sdu::Drawing& d, auto& state, Layout& lyt, auto& wrapper) {
			if (member_t::get(state)) {
				wrapper.forEach([&](auto& cell) {
					cell.control().layout() = lyt;
				});
				wrapper.calcChildLayouts(d, state);
				wrapper.forEach([&](auto& cell) {
					lyt.mMinSize = glm::max(lyt.mMinSize, cell.layout().mMinSize);
				});
			} else {
				// Zero size (invisible)
				lyt.mMinSize = {};
			}
		}

		void draw(sdu::Drawing& d, auto& state, Layout& lyt, auto& wrapper) {
			if (member_t::get(state)) {
				wrapper.forEach([&](auto& cell) {
					cell.control().draw(d, state);
				});
			}
		}
	};
	static constexpr OptionalContainerImpl<> OptionalContainer{};
}