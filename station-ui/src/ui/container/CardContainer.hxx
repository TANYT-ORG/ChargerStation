/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/RectRounded.hxx>
#include <draw/units/Drawing.hxx>

namespace sui {
	template<
		consteval_float rounding_v = 5.0f,
		Color color_v = Colors::WHITE
	>
	struct CardContainerImpl {
		template<consteval_float new_rounding_v>
		consteval decltype(auto) rounding() const {
			return sui::poof<CardContainerImpl<new_rounding_v, color_v>>();
		}
		template<Color new_color_v>
		consteval decltype(auto) color() const {
			return sui::poof<CardContainerImpl<rounding_v, new_color_v>>();
		}

		void draw(sdu::Drawing& drawing, auto& state, auto& lyt, auto& wrapper) {
			if (lyt.size().x <= 0.0f or lyt.size().y <= 0.0f) {
				return;
			}
			sdu::Drawing bg = drawing.derive();
			bg.draw<sdu::RectRounded>(lyt.min(), lyt.max(), rounding_v, Colors::WHITE);
			drawing.draw(bg, color_v);

			wrapper.forEach([&](auto& cell) {
				cell.control().draw(drawing, state);
			});
		}
	};
	static constexpr CardContainerImpl CardContainer;
}