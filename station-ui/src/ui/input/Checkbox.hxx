/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <draw/units/RectRounded.hxx>
#include <draw/units/Rect.hxx>
#include <input/InputManager.hxx>
#include <input/MouseInput.hxx>
#include <ui/Bind.hxx>
#include <ui/Control.hxx>
#include <ui/common/Icon.hxx>
#include <util/consteval_float.hxx>

#include <glm/vec2.hpp>

namespace sui {
	struct CheckboxChecked {
		bool mChecked = false;
	};

	template<
		typename bind_t = Bind,
		typename member_t = Member,
		consteval_float outline_thickness_v = 1.0f,
		Color outline_color_v = Colors::BLACK,
		Color check_color_v = Colors::WHITE,
		Color enabled_color_v = Colors::GREEN,
		Color disabled_color_v = Colors::GRAY
	>
	struct CheckboxImpl {
		using bind_type = bind_t;
		using member_type = member_t;

		static constexpr auto CheckIconV = Control.of(Icon.icon<Icons::CHECK>().icon_size<12.0f>().color<check_color_v>());
		using CheckIconT = std::decay_t<decltype(CheckIconV)>;

		template<typename new_bind_t = Bind>
		consteval decltype(auto) that() const {
			return sui::poof<CheckboxImpl<new_bind_t, member_type, outline_thickness_v, outline_color_v, check_color_v, enabled_color_v, disabled_color_v>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<CheckboxImpl<typename Bind::template fn<new_bind_v>, member_type, outline_thickness_v, outline_color_v, check_color_v, enabled_color_v, disabled_color_v>>();
		}
		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<CheckboxImpl<bind_type, new_member_t, outline_thickness_v, outline_color_v, check_color_v, enabled_color_v, disabled_color_v>>();
		}

		void calcLayout(sdu::Drawing& drawing, auto& screen, Layout& lyt, auto& wrapper) {
			lyt.mMinSize = glm::vec2{ 24.0f };

#undef min // Fuck you windows
			// Use the smaller dimension for both, retain a square shape.
			const auto dim = glm::min(lyt.size().x, lyt.size().y);
			lyt.setSize(glm::vec2{ dim });
		}

		void draw(sdu::Drawing& drawing, auto& screen, Layout& lyt, auto& wrapper) {
			mAnimProg += drawing.getDeltaTime().count() * (member_type::get(screen) ? 1.0f : -1.0f) * 8.0f;
			mAnimProg = glm::clamp(mAnimProg, 0.0f, 1.0f);

			// Draw the checkbox outline/background
			//drawing.setName("Checkbox Background");
			drawing.draw<sdu::RectRounded>(lyt.min(), lyt.max(), 8.0f, outline_color_v);
			const auto color = disabled_color_v.lerp(enabled_color_v, mAnimProg);
			drawing.draw<sdu::RectRounded>(lyt.min() + glm::vec2{ outline_thickness_v }, lyt.max() - glm::vec2{ outline_thickness_v }, 5.0f, color);

			if (mAnimProg > 0.0f) {
				sdu::Drawing check = drawing.derive(sdu::Drawing::Type::COLOR);
				//check.setName("Checkbox Check Color");
				// Clip the icon for the animation
				sdu::Drawing mask = drawing.derive(sdu::Drawing::Type::MASK);
				//mask.setName("Checkbox Check Mask");
				const auto x = glm::lerp(lyt.size().x, 0.0f, mAnimProg);
				mask.draw<sdu::Rect>(lyt.pos(), lyt.pos() + glm::vec2{ x, lyt.size().y }, Colors::BLACK);

				// Draw the check icon
				mCheckIcon.layout().setMin(lyt.min());
				mCheckIcon.layout().setMax(lyt.max());
				mCheckIcon.draw(check, screen);

				drawing.draw<sdu::Drawing>(check, mask);
			}
		}

		template<typename event_t>
		void preEventHook(event_t* event, auto& screen, Layout& lyt, auto& wrapper) {}

		template<typename event_t, typename layout_t = Layout>
		void on(event_t* event, auto& screen, layout_t& lyt, auto& wrapper) {
			preEventHook(event, screen, lyt, wrapper);

			using state_t = std::decay_t<decltype(screen)>;
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			using binder = bind_type::template binder<event_t, state_t, layout_t, wrapper_t>;
			if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
				binder::on(event, screen, lyt, wrapper);
			}
		}

		void preEventHook(MouseButton* event, auto& screen, Layout& lyt, auto& wrapper) {
			const auto& in = App::inst().get<InputManager>();
			const auto mouse = in.getMousePosition();
			const auto toggle = MouseButton::Button::Left == event->mButton and not event->mPressed and lyt.overlaps(mouse);

			if (not toggle) { return; }

			// Flip the state
			member_type::set(screen, not member_type::get(screen));
			CheckboxChecked checkedEvent{ member_type::get(screen) };
			on(&checkedEvent, screen, lyt, wrapper);
		}

		float mAnimProg = 0.0f;
		CheckIconT mCheckIcon{};
	};
	static constexpr CheckboxImpl<> Checkbox;
}
