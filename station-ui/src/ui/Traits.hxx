#pragma once

#include <draw/units/Drawing.hxx>

namespace sui {
	struct Layout;

	// These concepts are the "does this widget support X?" checks used throughout the
	// UI wrappers. They let ControlBase select behavior at compile time instead of using
	// a virtual interface for every control.
	template <typename type_t>
	concept HasInit = requires(type_t* a) {
		{ a->init() } -> std::same_as<void>;
	};

	template <typename type_t, typename state_t, typename wrapper_t>
	concept IsDrawable = requires(type_t* a, sdu::Drawing& drawing, state_t& state, Layout& layout, wrapper_t& wrapper) {
		{ a->draw(drawing, state, layout, wrapper) } -> std::same_as<void>;
	};

	template<typename type_t, typename state_t, typename wrapper_t>
	concept IsLayoutCalculable = requires(type_t* a, sdu::Drawing& drawing, state_t& state, Layout& layout, wrapper_t& wrapper) {
		{ a->calcLayout(drawing, state, layout, wrapper) } -> std::same_as<void>;
	};

	template<typename type_t, typename event_t, typename state_t, typename wrapper_t>
	concept IsListening = requires(type_t* a, event_t* event, state_t& state, Layout& layout, wrapper_t& wrapper) {
		{ a->on(event, state, layout, wrapper) };
	};

	template<typename type_t>
	concept IsBuildable = requires(type_t& a) {
		{ a.build() };
	};

	template<typename type_t>
	concept IsWrapper = requires(type_t& a) {
		{ typename type_t::implementation_type{} } -> std::convertible_to<typename type_t::implementation_type>;
	};
}
