/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Circle.hxx>
#include <draw/units/Line.hxx>
#include <input/MouseInput.hxx>
#include <ui/Bind.hxx>

namespace sui {
	struct SliderChanged {
		float mValue = 0.0f;
	};

	template<
		typename bind_t = Bind,
		typename member_t = Member
	>
	struct SliderImpl {
		using bind_type = bind_t;
		using member_type = member_t;

		template<typename new_bind_t = Bind>
		consteval decltype(auto) that() const {
			return sui::poof<SliderImpl<new_bind_t, member_type>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<SliderImpl<typename Bind::template fn<new_bind_v>, member_type>>();
		}
		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<SliderImpl<bind_type, new_member_t>>();
		}

		void calcLayout(auto& dc, auto& screen, auto& layout, auto& wrapper) {
			layout.mMinSize = glm::vec2{ 20.0f };
		}

		template<typename screen_t>
		void draw(auto& drawing, screen_t& screen, auto& layout, auto& wrapper) {
			auto pos = layout.pos();
			auto size = layout.size();
			auto width = 3.0f;

			mStart = glm::vec2{ pos.x, pos.y + (size.y * 0.5f) };
			mEnd = glm::vec2{ pos.x + size.x, pos.y + (size.y * 0.5f) };

			drawing.template draw<sdu::Line>(mStart, mEnd, Colors::WHITE, width);

			auto where = glm::lerp(mStart, mEnd, member_type::get(screen));
			drawing.template draw<sdu::Circle>(where, width * 2.0f, Colors::WHITE);
		}

		template<typename screen_t, typename layout_t = Layout, typename wrapper_t = ControlBase<>>
		void on(MouseMotion* event, screen_t& screen, layout_t& layout, wrapper_t& wrapper) {
			mHovered = layout.overlaps(event->mPosition);
			if (mDragging) {
				auto value = (event->mPosition.x - mStart.x) * ((1.0f) / (mEnd.x - mStart.x));
				value = glm::clamp(value, 0.0f, 1.0f);

				member_type::set(screen, value);

				using binder = bind_type::template binder<SliderChanged, screen_t, layout_t, wrapper_t>;
				if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
					SliderChanged changed{ member_type::get(screen) };
					binder::on(&changed, screen, layout, wrapper);
				}
			}
		}

		void on(MouseButton* event, auto& screen, auto& layout, auto& wrapper) {
			if (mHovered and event->mPressed) {
				mDragging = true;
			} else if (not event->mPressed) {
				mDragging = false;
			}
		}

		glm::vec2 mStart{};
		glm::vec2 mEnd{};
		bool mHovered = false;
		bool mDragging = false;
	};
	static constexpr SliderImpl<> Slider;
}
