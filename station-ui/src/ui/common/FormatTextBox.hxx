/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <Color.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/TextWrapRegion.hxx>
#include <draw/units/TextWrapped.hxx>
#include <util/assert.hxx>
#include <spatial/Layout.hxx>
#include <ui/Alignment.hxx>
#include <ui/Bind.hxx>

#include <format>

#include <util/consteval_float.hxx>
#include <util/fixed_string.hxx>
#include <util/poof.hxx>

namespace sui {
	template<
		fixed_string format_v = "",
		consteval_float text_size_v = 16.0f,
		auto color_v = Colors::WHITE,
		AlignmentX x_align_v = AlignmentX::Center,
		AlignmentY y_align_v = AlignmentY::Top,
		typename... member_ts
	>
	struct FormatTextBoxImpl {
		static constexpr auto format_value = format_v;
		static constexpr float size_value = text_size_v;
		static constexpr auto color_value = color_v;

		template<fixed_string new_format_v, auto... member_vs>
		consteval decltype(auto) format() const {
			return sui::poof<FormatTextBoxImpl<new_format_v, text_size_v, color_value, x_align_v, y_align_v, Member::var<member_vs>...>>();
		}

		template<consteval_float new_text_size_v = 16.0f>
		consteval decltype(auto) text_size() const {
			return sui::poof<FormatTextBoxImpl<format_value, new_text_size_v, color_value, x_align_v, y_align_v, member_ts...>>();
		}

		template<auto new_color_v = Colors::WHITE>
		consteval decltype(auto) color() const {
			return sui::poof<FormatTextBoxImpl<format_value, text_size_v, new_color_v, x_align_v, y_align_v, member_ts...>>();
		}

		template<AlignmentX new_x_align_v, AlignmentY new_y_align_v>
		consteval decltype(auto) align() const {
			return sui::poof<FormatTextBoxImpl<format_value, text_size_v, color_value, new_x_align_v, new_y_align_v, member_ts...>>();
		}

		template<AlignmentX new_x_align_v>
		consteval decltype(auto) align_x() const {
			return align<new_x_align_v, y_align_v>();
		}

		template<AlignmentY new_y_align_v>
		consteval decltype(auto) align_y() const {
			return align<x_align_v, new_y_align_v>();
		}

		template<auto... member_vs>
		consteval decltype(auto) uses() const {
			return sui::poof<FormatTextBoxImpl<format_value, text_size_v, color_value, x_align_v, y_align_v, Member::var<member_vs>...>>();
		}

		void calcLayout(Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			auto formatted = std::format(format_v, member_ts::get(state)...);
			if (layout.isConfined()) {
				layout.setMinSize(drawing.calc<TextWrapRegion>(layout.confinement().size().x, formatted, size_value));
			} else {
				layout.setMinSize(drawing.calc<TextSize>(formatted, size_value));
			}
		}

		void draw(Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			auto formatted = std::format(format_v, member_ts::get(state)...);
			if (layout.isConfined()) {
				drawing.draw<TextWrapped>(formatted, size_value, layout.pos(), layout.confinement().size().x, x_align_v, y_align_v, color_value);
			} else {
				drawing.draw<Text>(layout.pos(), formatted, size_value, color_value);
			}
		}
	};

	static constexpr FormatTextBoxImpl<> FormatTextBox{};
}
