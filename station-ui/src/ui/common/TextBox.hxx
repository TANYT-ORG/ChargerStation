/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/TextWrapRegion.hxx>
#include <draw/units/TextWrapped.hxx>
#include <util/assert.hxx>
#include <ui/Alignment.hxx>
#include <spatial/Layout.hxx>
#include <ui/Builder.hxx>
#include <util/consteval_float.hxx>
#include <util/fixed_string.hxx>

namespace sui {
	template<
		fixed_string text_v = "",
		consteval_float text_size_v = 16.0f,
		auto color_v = Colors::WHITE,
		AlignmentX x_align_v = AlignmentX::Center,
		AlignmentY y_align_v = AlignmentY::Top
	>
	struct TextBoxImpl {
		static constexpr auto text_value = text_v;
		static constexpr float size_value = text_size_v;
		static constexpr auto color_value = color_v;
		static constexpr auto x_align_value = x_align_v;
		static constexpr auto y_align_value = y_align_v;

		template<fixed_string new_text_v>
		consteval decltype(auto) text() const {
			return sui::poof<TextBoxImpl<new_text_v, text_size_v, color_value, x_align_value, y_align_value>>();
		}

		template<consteval_float new_text_size_v = 16.0f>
		consteval decltype(auto) text_size() const {
			return sui::poof<TextBoxImpl<text_value, new_text_size_v, color_value, x_align_value, y_align_value>>();
		}

		template<auto new_color_v = Colors::WHITE>
		consteval decltype(auto) color() const {
			return sui::poof<TextBoxImpl<text_value, text_size_v, new_color_v, x_align_value, y_align_value>>();
		}

		template<auto new_x_align_v = AlignmentX::Center>
		consteval decltype(auto) align_x() const {
			return sui::poof<TextBoxImpl<text_value, text_size_v, color_value, new_x_align_v, y_align_value>>();
		}

		template<auto new_y_align_v = AlignmentY::Top>
		consteval decltype(auto) align_y() const {
			return sui::poof<TextBoxImpl<text_value, text_size_v, color_value, x_align_value, new_y_align_v>>();
		}

		void calcLayout(sdu::Drawing& drawing, auto& screen, Layout& layout, auto& wrapper) {
			const float wrapWidth = layout.isConfined()
				? layout.confinement().size().x
				: layout.mMinSize.x;
			layout.setMinSize(drawing.calc<sdu::TextWrapRegion>(wrapWidth, text_value, size_value));
		}

		template<typename screen_t>
		void draw(sdu::Drawing& drawing, screen_t& screen, Layout& layout, auto& wrapper) {
			const float wrapWidth = layout.isConfined() ? layout.confinement().size().x : layout.size().x;
			drawing.draw<sdu::TextWrapped>(text_value, size_value, layout.pos(), wrapWidth, x_align_value, y_align_value, color_value);
		}
	};
	static constexpr TextBoxImpl<> TextBox;
}
