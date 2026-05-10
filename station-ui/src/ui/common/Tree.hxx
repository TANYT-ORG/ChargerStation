/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/TextSize.hxx>
#include <draw/units/TextHeight.hxx>
#include <draw/units/Text.hxx>
#include <input/MouseInput.hxx>
#include <input/TouchInput.hxx>
#include <ui/Bind.hxx>
#include <spatial/Layout.hxx>
#include <util/fixed_string.hxx>
#include <util/consteval_float.hxx>

namespace sui {
	template<
		fixed_string text_v = "",
		consteval_float text_size_v = 16.0f,
		consteval_float indent_v = 6.0f,
		glm::vec4 padding_v = glm::vec4{4.0f},
		typename bind_t = Bind,
		typename member_t = Member
	>
	struct TreeImpl {
		static constexpr auto text_value = text_v;
		static constexpr auto size_value = text_size_v;
		static constexpr auto indent_value = indent_v;
		static constexpr auto padding_value = padding_v;
		using bind_type = bind_t;
		using member_type = member_t;

		template<fixed_string new_text_v>
		consteval decltype(auto) text() const {
			return TreeImpl<new_text_v, size_value, indent_value, padding_value, bind_type, member_type>{};
		}
		template<consteval_float new_size_v>
		consteval decltype(auto) text_size() const {
			return TreeImpl<text_value, new_size_v, indent_value, padding_value, bind_type, member_type>{};
		}
		template<consteval_float new_indent_v>
		consteval decltype(auto) indent() const {
			return TreeImpl<text_value, size_value, new_indent_v, padding_value, bind_type, member_type>{};
		}

		template<typename new_binding_t = Bind>
		consteval decltype(auto) that() const {
			return TreeImpl<text_value, size_value, indent_value, padding_value, new_binding_t, member_type>{};
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return TreeImpl<text_value, size_value, indent_value, padding_value, typename Bind::template fn<new_bind_v>, member_type>{};
		}
		template<typename new_member_t>
		consteval decltype(auto) uses() const {
			return TreeImpl<text_value, size_value, indent_value, padding_value, bind_type, new_member_t>{};
		}

		void calcMinSize(Drawing& drawing, auto& screen, Layout& layout, auto& wrapper) {
			layout.mMinSize = {};
			if constexpr (not text_value.empty()) {
				layout.mMinSize = glm::vec2{padding_value} + drawing.calc<sdu::TextSize>(text_value, size_value) + glm::vec2{padding_value.z, padding_value.w};
			}
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				layout.mMinSize.x = glm::max(layout.mMinSize.x, cell.control().layout().mMinSize.x);
				layout.mMinSize.y += cell.control().layout().mMinSize.y;
			});
		}

		void calcPos(Drawing& drawing, auto& screen, auto& layout, auto& wrapper) {
			auto y = layout.mPos.y;
			if constexpr (not text_value.empty()) {
				y += padding_value.y + drawing.calc<sdu::TextHeight>(text_value, size_value) + padding_value.w;
			}
			// Update the child control layout
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				cell.control().layout().mPos = layout.mPos;
				cell.control().layout().mPos.x += indent_value;
				cell.control().layout().mPos.y = y;
				y += cell.control().layout().mSize.y;
			});
		}

		void draw(Drawing& drawing, auto& screen, Layout& lyt, auto& wrapper) {
			auto textPos = glm::vec2{padding_value} + lyt.mDrawPos + glm::vec2{padding_value.z, padding_value.w};
			drawing.draw<sdu::Text>(textPos, text_value, size_value, Colors::GRAY);

			wrapper.forEach([&](auto& cell) {
				cell.mControl.draw(drawing, screen);
			});
		}

		void preEventHook(MouseMotion* event, auto& screen, Layout& layout, auto& wrapper) {
			mHovered = layout.overlaps(event->mPosition);
		}

		void preEventHook(MouseButton* event, auto& screen, Layout& layout, auto& wrapper) {
			if (event->mButton != MouseButton::Button::Left)
				return;
			if (!mHovered)
				return;
		}

		void preEventHook(TouchDown* event, auto& screen, Layout& layout, auto& wrapper) {
			mHovered = layout.overlaps(event->mPosition);
			mTouchStarted = mHovered;
		}
		void preEventHook(TouchMotion* event, auto& screen, Layout& layout, auto& wrapper) {
			mHovered = layout.overlaps(event->mPosition);
		}
		void preEventHook(TouchUp* event, auto& screen, Layout& layout, auto& wrapper) {
			if (mHovered && mTouchStarted) {

			}
			mHovered = false;
		}

		void preEventHook(auto* event, auto& screen, Layout& layout, auto& wrapper) {}

		template<typename event_t, typename screen_t, typename layout_t = Layout, typename wrapper_t = ControlBase<>>
		void on(event_t* event, screen_t& screen, layout_t& layout, wrapper_t& wrapper) {
			preEventHook(event, screen, layout, wrapper);

			using binder = bind_type::template binder<event_t, screen_t, layout_t, wrapper_t>;
			// If our handler is void then we don't want to handle the event
			if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
				binder::on(event, screen, layout, wrapper);
			}
		}

		bool mTouchStarted = false;
		bool mHovered = false;
    	consteval_float mHoverProg = 0.0f;
	};
	static constexpr TreeImpl<> Tree;
}
