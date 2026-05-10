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

#include <util/consteval_float.hxx>

#define ASSIGN_UNICODE(e_icon, unicode_v) \
template<> struct IconTraits<e_icon> { \
	static constexpr auto icon = e_icon; \
	static constexpr auto unicode = unicode_v; \
}

namespace sui {
	enum struct Icons {
		CALENDAR,
		CHECK,
		CLOSE,
		QUESTION,
		SEARCH,
		USER,
		MUSIC,
		EDIT,
		BACKWARD,
		COMPRESS,
		EJECT,
		EXPAND,
		FAST_BACKWARD,
		FAST_FORWARD,
		FORWARD,
		PAUSE,
		PLAY,
		RANDOM, // Shuffle?
		STOP,
		LAYER,
		HEADPHONE,
		USB,
		GAMEPAD,
		GEAR
	};

	template<Icons icon_v>
	struct IconTraits {
		static constexpr auto icon = icon_v;
		static constexpr auto unicode = u"\uF100";
	};
	ASSIGN_UNICODE(Icons::CALENDAR, u"\uF10F");
	ASSIGN_UNICODE(Icons::CHECK, u"\uF111");
	ASSIGN_UNICODE(Icons::CLOSE, u"\uF114");
	ASSIGN_UNICODE(Icons::QUESTION, u"\uF14A");
	ASSIGN_UNICODE(Icons::SEARCH, u"\uF14E");
	ASSIGN_UNICODE(Icons::USER, u"\uF15A");
	ASSIGN_UNICODE(Icons::MUSIC, u"\uF175");
	ASSIGN_UNICODE(Icons::EDIT, u"\uF17F");
	ASSIGN_UNICODE(Icons::BACKWARD, u"\uF180");
	ASSIGN_UNICODE(Icons::COMPRESS, u"\uF181");
	ASSIGN_UNICODE(Icons::EJECT, u"\uF182");
	ASSIGN_UNICODE(Icons::EXPAND, u"\uF183");
	ASSIGN_UNICODE(Icons::FAST_BACKWARD, u"\uF184");
	ASSIGN_UNICODE(Icons::FAST_FORWARD, u"\uF185");
	ASSIGN_UNICODE(Icons::FORWARD, u"\uF186");
	ASSIGN_UNICODE(Icons::PAUSE, u"\uF187");
	ASSIGN_UNICODE(Icons::PLAY, u"\uF188");
	ASSIGN_UNICODE(Icons::RANDOM, u"\uF189");
	ASSIGN_UNICODE(Icons::STOP, u"\uF18B");
	ASSIGN_UNICODE(Icons::LAYER, u"\uF18C");
	ASSIGN_UNICODE(Icons::HEADPHONE, u"\uF18E");
	ASSIGN_UNICODE(Icons::USB, u"\uF190");
	ASSIGN_UNICODE(Icons::GAMEPAD, u"\uF191");
	ASSIGN_UNICODE(Icons::GEAR, u"\uF1A5");

	template<
		Icons icon_v = Icons::QUESTION,
		consteval_float icon_size_v = 16.0f,
		auto color_v = Colors::WHITE,
		AlignmentX x_align_v = AlignmentX::Center,
		AlignmentY y_align_v = AlignmentY::Center
	>
	struct IconImpl {
		static constexpr auto icon_value = icon_v;
		static constexpr float size_value = icon_size_v;
		static constexpr auto color_value = color_v;

		template<Icons new_icon_v>
		consteval decltype(auto) icon() const {
			return IconImpl<new_icon_v, size_value, color_value, x_align_v, y_align_v>{};
		}

		template<consteval_float new_icon_size_v = 16.0f>
		consteval decltype(auto) icon_size() const {
			return IconImpl<icon_value, new_icon_size_v, color_value, x_align_v, y_align_v>{};
		}

		template<auto new_color_v = Colors::WHITE>
		consteval decltype(auto) color() const {
			return IconImpl<icon_value, size_value, new_color_v, x_align_v, y_align_v>{};
		}

		template<AlignmentX new_x_align_v, AlignmentY new_y_align_v>
		consteval decltype(auto) align() const {
			return IconImpl<icon_value, size_value, color_value, new_x_align_v, new_y_align_v>{};
		}
		template<AlignmentX new_x_align_v>
		consteval decltype(auto) align_x() const {
			return align<new_x_align_v, y_align_v>();
		}
		template<AlignmentY new_y_align_v>
		consteval decltype(auto) align_y() const {
			return align<x_align_v, new_y_align_v>();
		}

		constexpr glm::vec2 calcIconSize(sdu::Drawing& drawing, const Layout& layout, const float pt) const {
			using icon_traits = IconTraits<icon_value>;
			return drawing.calc<sdu::TextSize>(icon_traits::unicode, pt, FontManager::Font::FeatherIcon);
		}

		template<typename screen_t>
		void calcLayout(sdu::Drawing& drawing, screen_t& screen, Layout& layout, auto& wrapper) {
			layout.mMinSize = calcIconSize(drawing, layout, size_value);
		}

		template<typename screen_t>
		void draw(sdu::Drawing& drawing, screen_t& screen, Layout& layout, auto& wrapper) {
			auto iconPos = layout.pos();
			auto iconSize = calcIconSize(drawing, layout, size_value);
			// min size is the text size, so we align according to that
			static constexpr bool shouldAlign = x_align_v != AlignmentX::Left && y_align_v != AlignmentY::Top;
			if constexpr (shouldAlign) {
				// If the size is actually bigger
				if (glm::any(glm::greaterThan(layout.size(), layout.mMinSize))) {
					if constexpr (x_align_v == AlignmentX::Center) {
						iconPos.x += (layout.size().x * 0.5f) - (iconSize.x * 0.5f);
					}
					if constexpr (x_align_v == AlignmentX::Right) {
						iconPos.x += layout.size().x - iconSize.x;
					}
					if constexpr (y_align_v == AlignmentY::Center) {
						iconPos.y += (layout.size().y * 0.5f) - (iconSize.y * 0.5f);
					}
					if constexpr (y_align_v == AlignmentY::Bottom) {
						iconPos.y += layout.size().y - iconSize.y;
					}
				}
			}

			using icon_traits = IconTraits<icon_value>;
			drawing.draw<sdu::Text>(iconPos, icon_traits::unicode, iconSize.y * 1.5f, color_value, FontManager::Font::FeatherIcon);
		}
	};
	static constexpr IconImpl<> Icon;
}