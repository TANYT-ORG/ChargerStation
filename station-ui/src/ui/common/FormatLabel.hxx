/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <Color.hxx>
#include <draw/units/Text.hxx>
#include <draw/units/TextSize.hxx>
#include <ui/Alignment.hxx>
#include <ui/Bind.hxx>
#include <util/consteval_float.hxx>
#include <util/fixed_string.hxx>
#include <util/poof.hxx>

namespace sui {
	template<
		fixed_string format_v = "",
		consteval_float text_size_v = 16.0f,
		auto color_v = Colors::WHITE,
		AlignmentX x_align_v = AlignmentX::Center,
		AlignmentY y_align_v = AlignmentY::Center,
		typename... member_ts
	>
	struct FormatLabelImpl {
		static constexpr auto format_value = format_v;
		static constexpr float size_value = text_size_v;
		static constexpr auto color_value = color_v;

		template<fixed_string new_format_v, auto... member_vs>
		consteval decltype(auto) format() const {
			return sui::poof<FormatLabelImpl<new_format_v, text_size_v, color_value, x_align_v, y_align_v, Member::var<member_vs>...>>();
		}

		template<consteval_float new_text_size_v = 16.0f>
		consteval decltype(auto) text_size() const {
			return sui::poof<FormatLabelImpl<format_value, new_text_size_v, color_value, x_align_v, y_align_v, member_ts...>>();
		}

		template<auto new_color_v = Colors::WHITE>
		consteval decltype(auto) color() const {
			return sui::poof<FormatLabelImpl<format_value, text_size_v, new_color_v, x_align_v, y_align_v, member_ts...>>();
		}

		template<AlignmentX new_x_align_v, AlignmentY new_y_align_v>
		consteval decltype(auto) align() const {
			return sui::poof<FormatLabelImpl<format_value, text_size_v, color_value, new_x_align_v, new_y_align_v, member_ts...>>();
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
			return sui::poof<FormatLabelImpl<format_value, text_size_v, color_value, x_align_v, y_align_v, Member::var<member_vs>...>>();
		}

		template<typename screen_t>
		void calcLayout(Drawing& drawing, screen_t& screen, Layout& layout, auto& wrapper) {
			auto formatted = std::format(format_v, member_ts::get(screen)...);
			layout.mMinSize = drawing.template calc<sdu::TextSize>(formatted, size_value);
		}

		template<typename screen_t>
		void draw(sdu::Drawing& drawing, screen_t& screen, Layout& layout, auto& wrapper) {
			auto textPos = layout.pos();
			// min size is the text size, so we align according to that
			static constexpr bool shouldAlign = x_align_v != AlignmentX::Left && y_align_v != AlignmentY::Top;
			if constexpr (shouldAlign) {
				if constexpr (x_align_v == AlignmentX::Center) {
					textPos.x += (layout.size().x * 0.5f) - (layout.mMinSize.x * 0.5f);
				}
				if constexpr (x_align_v == AlignmentX::Right) {
					textPos.x += layout.size().x - layout.mMinSize.x;
				}
				if constexpr (y_align_v == AlignmentY::Center) {
					textPos.y += (layout.size().y * 0.5f) - (layout.mMinSize.y * 0.5f);
				}
				if constexpr (y_align_v == AlignmentY::Bottom) {
					textPos.y += layout.size().y - layout.mMinSize.y;
				}
			}

			auto formatted = std::format(format_v, member_ts::get(screen)...);
			drawing.draw<sdu::Text>(textPos, formatted, size_value, color_value);
		}
	};
	static constexpr FormatLabelImpl<> FormatLabel{};
}