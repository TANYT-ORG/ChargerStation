/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <util/poof.hxx>

#include <glm/vec2.hpp>
#include <glm/vec4.hpp>

namespace sui {
	template<glm::vec4 margin_v = glm::vec4{3.0f}>
	struct MarginContainerImpl {
		static constexpr auto margin_value = margin_v;

		template<glm::vec4 new_margin_v = glm::vec4{3.0f}>
		consteval decltype(auto) margin() const {
			return sui::poof<MarginContainerImpl<new_margin_v>>();
		}

		template<float new_margin_v = 3.0f>
		consteval decltype(auto) margin_x() const {
			return sui::poof<MarginContainerImpl<glm::vec4{new_margin_v, margin_value.y, margin_value.z, margin_value.w}>>();
		}
		template<float new_margin_v = 3.0f>
		consteval decltype(auto) margin_y() const {
			return sui::poof<MarginContainerImpl<glm::vec4{margin_value.x, new_margin_v, margin_value.z, margin_value.w}>>();
		}
		template<float new_margin_v = 3.0f>
		consteval decltype(auto) margin_z() const {
			return sui::poof<MarginContainerImpl<glm::vec4{margin_value.x, margin_value.y, new_margin_v, margin_value.w}>>();
		}
		template<float new_margin_v = 3.0f>
		consteval decltype(auto) margin_w() const {
			return sui::poof<MarginContainerImpl<glm::vec4{margin_value.x, margin_value.y, margin_value.z, new_margin_v}>>();
		}

		template<glm::vec2 new_margin_v = glm::vec2{3.0f}>
		consteval decltype(auto) h_margin() const {
			return margin_x<new_margin_v.x>().template margin_z<new_margin_v.y>();
		}
		template<glm::vec2 new_margin_v = glm::vec2{3.0f}>
		consteval decltype(auto) v_margin() const {
			return margin_y<new_margin_v.x>().template margin_w<new_margin_v.y>();
		}

		void calcLayout(auto& drawing, auto& state, Layout& layout, auto& wrapper) {
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;
				static_assert(not glm::any(props_t::shrink_value), "MarginContainer only supports normal cells without properties (E.g. you cannot use Shrink with it)");

				auto& control = cell.control();
				auto& lyt = control.layout();

				lyt.setMin(layout.min() + glm::vec2{ margin_value });
				lyt.setMax(layout.max() - glm::vec2{ margin_value.z, margin_value.w });
			});

			if (layout.isConfined()) {
				auto confinedMax = layout.confinement();
				confinedMax.setMin(confinedMax.min() + glm::vec2{ margin_value });
				confinedMax.setMax(confinedMax.max() - glm::vec2{ margin_value.z, margin_value.w });

				wrapper.forEach([&](auto& cell) {
					cell.control().layout().setMaxRegion(confinedMax);
				});
			}

			wrapper.calcChildLayouts(drawing, state);

			layout.mMinSize = {};
			wrapper.forEach([&](auto& cell) {
				auto marginMin = glm::vec2{ margin_value.x, margin_value.y } + cell.layout().mMinSize + glm::vec2{ margin_value.z, margin_value.w };
				layout.mMinSize = glm::max(layout.mMinSize, marginMin);
			});

			// Liberal mothers be like
			/*wrapper.forEach([](auto& child) {
				child.abort();
			});*/
		}
	};
	static constexpr MarginContainerImpl<> MarginContainer{};
}
