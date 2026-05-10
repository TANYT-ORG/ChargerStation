/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Circle.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/Line.hxx>
#include <input/MouseInput.hxx>
#include <spatial/Layout.hxx>
#include <ui/Bind.hxx>

#include <glm/vec2.hpp>

namespace sui {
	struct KnobChanged {
		float mValue = 0.0f;
	};

	template<
		typename bind_t = Bind,
		typename member_t = Member
	>
	struct KnobImpl {
		using bind_type = bind_t;
		using member_type = member_t;

		template<typename new_bind_t = Bind>
		consteval decltype(auto) that() const {
			return sui::poof<KnobImpl<new_bind_t, member_type>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<KnobImpl<typename Bind::template fn<new_bind_v>, member_type>>();
		}
		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<KnobImpl<bind_type, new_member_t>>();
		}

		void draw(sdu::Drawing& drawing, auto& screen, Layout& lyt, auto& wrapper) {
			const auto pos = lyt.pos() + (lyt.size() * 0.5f);
			const auto val_tau = member_type::get(screen) * glm::tau<float>();
#undef min // Fuck you microsoft
			const auto r = glm::min(lyt.size().x, lyt.size().y) * 0.5f;
			const auto rr = r - mThickness;
			const auto lend = pos + (glm::vec2{ std::sin(val_tau), -1.0f * std::cos(val_tau) } * rr);

			drawing.draw<sdu::Circle>(pos, r, Colors::BLACK);
			drawing.draw<sdu::Circle>(pos, rr, Colors::WHITE);
			drawing.draw<sdu::Line>(pos, lend, Colors::BLACK, mThickness);
		}

		void on(MouseButton* event, auto& screen, auto& lyt, auto& wrapper) {
			mDragging = event->mPressed and mHovered ? std::optional{ mMousePos } : std::nullopt;
		}

		void on(MouseMotion* event, auto& screen, auto& lyt, auto& wrapper) {
			mMousePos = event->mPosition;

			auto pos = lyt.pos() + (lyt.size() * 0.5f);
			auto r = glm::min(lyt.size().x, lyt.size().y) * 0.5f;
			mHovered = glm::distance(mMousePos, pos) < r;

			if (not mDragging.has_value()) {
				return;
			}

			const auto drag = mMousePos - mDragging.value_or(mMousePos);
			if (glm::length(drag) <= 1.0f) {
				return;
			}

			auto value = member_type::get(screen);
			auto drag_value = drag.x * 0.01f;
			auto result = value + drag_value;
			while (result < 0.0f) {
				result += 1.0f;
			}
			while (result > 1.0f) {
				result -= 1.0f;
			}
			member_type::set(screen, result);

			mDragging = mMousePos;
		}

		bool mHovered = false;
		static inline glm::vec2 mMousePos;
		static inline std::optional<glm::vec2> mDragging;
		float mThickness = 3.0f;
	};
	static constexpr KnobImpl Knob;
}
