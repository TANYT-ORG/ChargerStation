/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <Color.hxx>
#include <draw/units/RectRounded.hxx>
#include <input/MouseInput.hxx>
#include <input/TouchInput.hxx>
#include <ui/Bind.hxx>
#include <ui/Control.hxx>

#include <spdlog/spdlog.h>

namespace sui {
	struct ButtonState {
		bool mTouchStarted = false;
		bool mHovered = false;
		float mHoverProg = 0.0f;
	};

	struct ButtonPressed {
		ButtonState& button;
	};

	template<
		auto color_v = Colors::LIGHT_BLUE,
		auto hover_color_v = Colors::WHITE,
		typename bind_t = Bind
	>
	struct ButtonImpl {
		static constexpr auto color_value = color_v;
		static constexpr auto hover_color_value = hover_color_v;
		using bind_type = bind_t;

		template<auto new_color_v = Colors::LIGHT_BLUE>
		consteval decltype(auto) color() const {
			return sui::poof<ButtonImpl<new_color_v, hover_color_value, bind_type>>();
		}

		template<auto new_text_color_v = Colors::LIGHT_BLUE>
		consteval decltype(auto) hover_color() const {
			return sui::poof<ButtonImpl<color_value, new_text_color_v, bind_type>>();
		}

		template<typename new_bind_t>
		consteval decltype(auto) that() const {
			return sui::poof<ButtonImpl<color_value, hover_color_value, new_bind_t>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<ButtonImpl<color_value, hover_color_value, typename Bind::template fn<new_bind_v>>>();
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			mState.mHoverProg += drawing.getDeltaTime().count() * (mState.mHovered ? 1.0f : -1.0f) * 8.0f;
			mState.mHoverProg = std::clamp(mState.mHoverProg, 0.0f, 1.0f);

			auto color = drawing.derive();
			color.draw<sdu::RectRounded>(layout.min(), layout.max(), 5.0f, Colors::WHITE);
			drawing.draw<sdu::Drawing>(color, color_value.lerp(hover_color_value, mState.mHoverProg * 0.5f));

			wrapper.forEach([&](auto& cell) {
				cell.mControl.draw(drawing, state);
			});
		}

		template<typename event_t>
		void preEventHook(event_t* event, auto& state, Layout& layout, auto& wrapper) {}

		template<typename event_t, typename layout_t = Layout>
		void on(event_t* event, auto& state, layout_t& layout, auto& wrapper) {
			preEventHook(event, state, layout, wrapper);

			using state_t = std::decay_t<decltype(state)>;
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			using binder = bind_type::template binder<event_t, state_t, layout_t, wrapper_t>;
			// If our handler is void then we don't want to handle the event
			if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
				binder::on(event, state, layout, wrapper);
			}
		}

    	void preEventHook(MouseMotion* event, auto& state, Layout& layout, auto& wrapper) {
			mState.mHovered = layout.overlaps(event->mPosition);
		}

    	void preEventHook(MouseButton* event, auto& state, Layout& layout, auto& wrapper) {
			if (event->mButton != MouseButton::Button::Left)
				return;
			if (!mState.mHovered)
				return;

			// Actually trigger the press event
			ButtonPressed pressedEvent{ mState };
			on(&pressedEvent, state, layout, wrapper);
            mState.mHovered = false;
		}

		void preEventHook(TouchDown* event, auto& state, Layout& layout, auto& wrapper) {
			mState.mHovered = layout.overlaps(event->mPosition);
            mState.mTouchStarted = mState.mHovered;
		}
        void preEventHook(TouchMotion* event, auto& state, Layout& layout, auto& wrapper) {
            mState.mHovered = layout.overlaps(event->mPosition);
        }
		void preEventHook(TouchUp* event, auto& state, Layout& layout, auto& wrapper) {
            if (mState.mHovered && mState.mTouchStarted) {
            	// Trigger release event
            	ButtonPressed pressedEvent{ mState };
            	on(&pressedEvent, state, layout, wrapper);
            	mState.mHovered = false;
            }
			mState.mHovered = false;
		}

		ButtonState mState{};
	};
	static constexpr ButtonImpl<> Button{};
}
