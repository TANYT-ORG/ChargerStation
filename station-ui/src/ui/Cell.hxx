#pragma once

#include <util/poof.hxx>

#include <cstddef>

namespace sui {
	template<
		glm::bvec2 shrink_v = {}
	>
	struct CellProperties {
		// shrink_v tells containers whether this child should keep its natural size instead
		// of stretching to consume available space on each axis.
		static constexpr glm::bvec2 shrink_value = shrink_v;

		template<glm::bvec2 new_shrink_v>
		[[nodiscard]] constexpr decltype(auto) shrink() const {
			return sui::poof<CellProperties<new_shrink_v>>();
		}
	};
	static constexpr CellProperties Properties{};
	static constexpr CellProperties Shrink = Properties.shrink<glm::bvec2{true}>();

	template<
		std::size_t index_v = 0,
		std::size_t total_v = 0,
		auto control_fn = [] -> std::nullptr_t { return nullptr; },
		auto props_v = Properties
	>
	struct CellImpl {
		// A Cell is the metadata wrapper around one child control in a container.
		// It stores the child type plus information like "which child number am I?"
		// and layout hints such as shrink behavior.
		using control_type = std::decay_t<std::invoke_result_t<decltype(control_fn)>>;
		using properties_type = std::decay_t<decltype(props_v)>;

		static constexpr auto count = total_v;
		static constexpr auto index = index_v;
		static constexpr auto properties = props_v;

		template<std::size_t new_index_v>
		consteval decltype(auto) indexed_at() const {
			return sui::poof<CellImpl<new_index_v, count, control_fn, props_v>>();
		}
		template<std::size_t new_total_v>
		consteval decltype(auto) set_total() const {
			return sui::poof<CellImpl<index, new_total_v, control_fn, props_v>>();
		}
		template<auto new_control_fn>
		consteval decltype(auto) set_control() const {
			return sui::poof<CellImpl<index, total_v, new_control_fn, props_v>>();
		}
		template<auto new_props_v>
		consteval decltype(auto) with_props() const {
			return sui::poof<CellImpl<index, total_v, control_fn, new_props_v>>();
		}
	};

	template<typename spec_t>
	struct RuntimeCell {
		using spec_type = spec_t;
		using control_type = typename spec_t::control_type;
		using properties_type = typename spec_t::properties_type;

		static constexpr auto count = spec_t::count;
		static constexpr auto index = spec_t::index;
		static constexpr auto properties = spec_t::properties;

		constexpr auto& control() { return mControl; }
		[[nodiscard]] constexpr auto& control() const { return mControl; }
		// Shorthand for .control().layout()
		constexpr decltype(auto) layout() { return mControl.layout(); }
		constexpr decltype(auto) layout() const { return mControl.layout(); }

		control_type mControl{};
	};
	static constexpr CellImpl<> Cell;
}
