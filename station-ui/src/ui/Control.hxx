#pragma once

#include <spatial/Layout.hxx>
#include "Cell.hxx"
#include "Traits.hxx"

#include <draw/units/Drawing.hxx>
#include <util/poof.hxx>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/compatibility.hpp>

namespace sui {
	struct MouseMotion;

	struct NoneControl {};
	struct NoneState {};

#ifndef __cxxmg_if_constexpr_member
	template<bool has_init>
	struct ControlInit {};
	template<>
	struct ControlInit<true> {
		bool mInitialized = false;
	};
#endif

	template<auto implementation_v = sui::hold<NoneControl>(), typename owner_t = void, auto state_ptr = nullptr, auto mixin_v = nullptr, auto cell_props_v = Properties, auto... cell_v>
	struct ControlBase {
		// ControlBase is the heart of the UI DSL. Each chained call (of/with/use/mixin/...)
		// returns a *new type* describing the widget tree at compile time.
		using owner_type = owner_t;
		using implementation_type = drop<implementation_v>;
		using mixin_type = decltype(mixin_v);

		using storage_type = std::tuple<RuntimeCell<std::decay_t<decltype(cell_v)>>...>;
		static constexpr auto num_children = sizeof...(cell_v);
		using self_type = ControlBase;

		static constexpr bool has_init = HasInit<implementation_type>;

		// Replace the implementation object that supplies draw/calcLayout/on handlers.
		template<auto held_implementation_v>
		consteval decltype(auto) implements() const {
			return sui::poof<ControlBase<held_implementation_v, owner_type, state_ptr, mixin_v, cell_props_v, cell_v...>>();
		}

		// Associate this control with a state object or member pointer.
		template<auto new_state_ptr>
		consteval decltype(auto) use() const {
			return sui::poof<ControlBase<implementation_v, owner_type, new_state_ptr, mixin_v, cell_props_v, cell_v...>>();
		}

		// Change the default cell properties for the control
		template<auto new_props_v>
		consteval decltype(auto) cells() const {
			return sui::poof<ControlBase<implementation_v, owner_type, state_ptr, mixin_v, new_props_v, cell_v...>>();
		}

		// Accept either an implementation object, a wrapper, or another builder-like type.
		consteval decltype(auto) of(auto impl) const {
			using new_implementation_t = std::decay_t<decltype(impl)>;
			if constexpr (std::is_invocable_v<new_implementation_t>) {
				// Lambdas are treated as factories for another compile-time control description.
				return sui::poof<std::invoke_result_t<new_implementation_t>>();
			} else if constexpr (IsWrapper<new_implementation_t>) {
				return sui::poof<new_implementation_t>();
			} else if constexpr (IsBuildable<new_implementation_t>) {
				return of(impl.build());
			} else {
				static_assert(std::is_default_constructible_v<new_implementation_t>, "Control is not default constructible!");
				return implements<sui::hold<new_implementation_t>()>();
			}
		}

		// Set the owner type
		template<typename new_owner_t>
		consteval decltype(auto) owned_by() const {
			return sui::poof<ControlBase<implementation_v, new_owner_t, state_ptr, mixin_v, cell_props_v, cell_v...>>();
		}

		// A mixin wraps each child in another control. For example, a margin mixin lets a
		// container apply the same spacing wrapper to all children.
		consteval decltype(auto) mixin(auto new_mixin_v) const {
			return sui::poof<ControlBase<implementation_v, owner_type, state_ptr, new_mixin_v, cell_props_v, cell_v...>>();
		}

		// Append a child cell while updating the stored "total child count" metadata.
		template<auto new_cell_v>
		consteval decltype(auto) with_cell() const {
			return sui::poof<ControlBase<implementation_v, owner_type, state_ptr, mixin_v, cell_props_v, cell_v.template set_total<sizeof...(cell_v) + 1>()..., new_cell_v>>();
		}

		template<auto properties_v, auto new_control_fn>
		consteval decltype(auto) with() const;
		template<auto new_control_fn>
		consteval decltype(auto) with() const {
			return with<cell_props_v, new_control_fn>();
		}

		constexpr void forEach(auto&& callback) {
			return std::apply([&](auto&... cell) {
				(callback(cell), ...);
			}, mStorage);
		}
		constexpr void forEach(auto&& callback) const {
			return std::apply([&](const auto&... cell) {
				(callback(cell), ...);
			}, mStorage);
		}
		constexpr void rforEach(auto&& callback) {
			return std::apply([&](auto&... cell) {
				(..., callback(cell));
			}, mStorage);
		}
		constexpr void rforEach(auto&& callback) const {
			return std::apply([&](const auto&... cell) {
				(..., callback(cell));
			}, mStorage);
		}

		template<std::size_t cell_idx>
		decltype(auto) usingCell(auto&& callback) {
			return callback(std::get<cell_idx>(mStorage));
		}
		template<std::size_t cell_idx>
		decltype(auto) usingCell(auto&& callback) const {
			return callback(std::get<cell_idx>(mStorage));
		}

		template<std::size_t cell_idx>
		decltype(auto) getCell() {
			return std::get<cell_idx>(mStorage);
		}
		template<std::size_t cell_idx>
		decltype(auto) getCell() const {
			return std::get<cell_idx>(mStorage);
		}

		decltype(auto) calcLayout(sdu::Drawing& drawing) {
			ASSERT(state_ptr != nullptr, "Control has no state!");
			return calcLayout(drawing, *state_ptr);
		}
		decltype(auto) calcLayout(sdu::Drawing& drawing, auto& state) {
			if constexpr (state_ptr != nullptr) {
				return _calcLayout(drawing, *state_ptr);
			} else {
				return _calcLayout(drawing, state);
			}
		}
		void _calcLayout(sdu::Drawing& drawing, auto& state) {
			layout().fix();

			if constexpr (IsLayoutCalculable<implementation_type, decltype(state), self_type>) {
				implementation().calcLayout(drawing, state, layout(), *this);
			} else {
				// Default behavior: give children our current layout, let them compute their own
				// minimum size, then expand our minimum size to fit the largest child.
				forEach([&](auto& cell) {
					cell.control().layout() = mLayout;
				});
				calcChildLayouts(drawing, state);
				forEach([&](auto& cell) {
					layout().mMinSize = glm::max(layout().mMinSize, cell.layout().mMinSize);
				});
			}
		}

		decltype(auto) calcChildLayouts(sdu::Drawing& drawing) {
			ASSERT(state_ptr != nullptr, "Control has no state!");
			return calcChildLayouts(drawing, *state_ptr);
		}
		decltype(auto) calcChildLayouts(sdu::Drawing& drawing, auto& state) {
			if constexpr (state_ptr != nullptr) {
				return _calcChildLayouts(drawing, *state_ptr);
			} else {
				return _calcChildLayouts(drawing, state);
			}
		}
		void _calcChildLayouts(sdu::Drawing& drawing, auto& state) {
			forEach([&](auto& cell) {
				cell.control().calcLayout(drawing, state);
			});
		}

		// Draw the control using the state & implementation
		decltype(auto) draw(sdu::Drawing& drawing) {
			ASSERT(state_ptr != nullptr, "Control has no state!");
			return draw(drawing, *state_ptr);
		}
		decltype(auto) draw(sdu::Drawing& drawing, auto& state) {
			if constexpr (state_ptr != nullptr) {
				return _draw(drawing, *state_ptr);
			} else {
				return _draw(drawing, state);
			}
		}
		void _draw(sdu::Drawing& drawing, auto& state) {
			if constexpr (has_init) {
#ifdef __cxxmg_if_constexpr_member
				if (not mInitialized) {
					// Optional one-time hook for controls that need runtime setup.
					implementation().init();
					mInitialized = true;
				}
#else
				if (not mInit.mInitialized) {
					// Optional one-time hook for controls that need runtime setup.
					implementation().init();
					mInit.mInitialized = true;
				}
#endif
			}
			if constexpr (IsDrawable<implementation_type, decltype(state), self_type>) {
				/* This optimization doesn't work for all cases... need a way to enable/disable it where needed
				 *if (layout().overlaps(drawing.getSafeRegion())) {
					implementation().draw(drawing, state, layout(), *this);
				}*/
				implementation().draw(drawing, state, layout(), *this);
			} else {
				forEach([&](auto& cell) {
					cell.mControl.draw(drawing, state);
				});
			}
		}

		// Propagate events
		template<typename event_t>
		decltype(auto) on(event_t* event) {
			ASSERT(state_ptr != nullptr, "Control has no state!");
			return on(event, *state_ptr);
		}
		decltype(auto) on(auto* event, auto& state) {
			if constexpr (state_ptr != nullptr) {
				return _on(event, *state_ptr);
			} else {
				return _on(event, state);
			}
		}
		template<typename event_t, typename state_t>
		void _on(event_t* event, state_t& state) {
			if constexpr (IsListening<implementation_type, event_t, state_t, self_type>) {
				implementation().on(event, state, layout(), *this);
			} else {
				// Default event routing walks down into the child controls.
				forEach([&](auto& cell) {
					cell.mControl.on(event, state);
				});
			}
		}

		constexpr ControlBase() = default;
		constexpr ~ControlBase() = default;

		Layout& layout() { return mLayout; }
		[[nodiscard]] const Layout& layout() const { return mLayout; }
		implementation_type& implementation() { return mImplementation; }
		[[nodiscard]] const implementation_type& implementation() const { return mImplementation; }

		// The order of these will probably matter a lot performance-wise
		// TODO: Figure out the best order for these
		// These members exist on every instantiated control type, so their footprint matters.
		implementation_type mImplementation;
		Layout mLayout{};
		storage_type mStorage;
#ifdef __cxxmg_if_constexpr_member
		if constexpr (has_init) {
			bool mInitialized = false;
		}
#else
		ControlInit<has_init> mInit;
#endif

		static constexpr float mPosAnimSpeed = 8.0f;
	};
	static constexpr ControlBase Control;

	template <auto implementation_v, typename owner_t, auto state_ptr, auto mixin_v, auto cell_props_v, auto... cell_v>
	template <auto properties_v, auto new_control_fn>
	consteval decltype(auto) ControlBase<implementation_v, owner_t, state_ptr, mixin_v, cell_props_v, cell_v...>::with() const {
		// If the mixin_type is none
		if constexpr (std::is_same_v<mixin_type, std::nullptr_t>) {
			return with_cell<Cell.indexed_at<sizeof...(cell_v)>().template set_total<sizeof...(cell_v) + 1>().template set_control<new_control_fn>().template with_props<properties_v>()>();
		} else {
			// Otherwise, make a cell with the new control inside the mixin type
			// ReSharper disable once CppFunctionDoesntReturnValue
			return with_cell<Cell.indexed_at<sizeof...(cell_v)>().template set_total<sizeof...(cell_v) + 1>().template set_control<[] -> decltype(Control.of(mixin_v).template with<new_control_fn>()) { return {}; }>().template with_props<properties_v>()>();
		}
	}
}
