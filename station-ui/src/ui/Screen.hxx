#pragma once

#include "Control.hxx"

#include <draw/units/Drawing.hxx>
#include <event/Observer.hxx>
#include <input/KeyAction.hxx>
#include <input/MouseInput.hxx>
#include <input/TextAction.hxx>
#include <input/TouchInput.hxx>
#include <web/WSEvents.hxx>

namespace sui {
	using namespace sdu;

	template<auto control_fn = []{ return Control; }, auto state_ptr = nullptr>
	struct ScreenBase :
		Observer<MouseMotion>,
		Observer<MouseButton>,
		Observer<MouseScroll>,
		Observer<TouchDown>,
		Observer<TouchMotion>,
		Observer<TouchUp>,
		Observer<TextAction>,
		Observer<KeyAction>,
		Observer<WSConnectedEvent>,
		Observer<WSActionEvent>
	{
		// A Screen owns one top-level control tree and wires OS/web events into that tree.
		using control_type = std::decay_t<std::invoke_result_t<decltype(control_fn)>>;

		constexpr ScreenBase() = default;
		constexpr ~ScreenBase() override = default;

		template<auto new_control_fn>
		using with = ScreenBase<new_control_fn, state_ptr>;

		template<auto new_state_ptr = nullptr>
		using of = ScreenBase<control_fn, new_state_ptr>;

		// DEPRECATED! Use of<> instead
		template<auto new_state_ptr = nullptr>
		using state = of<new_state_ptr>;

		void calcLayout(Drawing& drawing) {
			static_assert(not std::is_same_v<decltype(mControl), std::nullptr_t>, "mControl is nullptr_t. Did you construct your control properly?");
			// Layout is explicit: controls first compute their minimum size requirements.
			if constexpr (state_ptr != nullptr) {
				mControl.calcLayout(drawing, *state_ptr);
			}
			// Then the root control is expanded to at least that minimum size.
			mControl.layout().setSize(glm::max(mControl.layout().size(), mControl.layout().mMinSize));
		}
		void draw(Drawing& drawing) {
			if constexpr (state_ptr != nullptr) {
				mControl.draw(drawing, *state_ptr);
			}
		};

		void onEvent(MouseMotion* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(MouseButton* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(MouseScroll* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(TouchDown* event) override {
			// SDL touch coordinates are normalized (0..1), so scale them into screen space first.
			event->mPosition *= mControl.layout().size();
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(TouchMotion* event) override {
			event->mPosition *= mControl.layout().size();
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(TouchUp* event) override {
			event->mPosition *= mControl.layout().size();
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(TextAction* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(KeyAction* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(WSConnectedEvent* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}
		void onEvent(WSActionEvent* event) override {
			if constexpr (state_ptr != nullptr) {
				mControl.on(event, *state_ptr);
			}
		}

		control_type mControl{};
	};

	using Screen = ScreenBase<>;
}
