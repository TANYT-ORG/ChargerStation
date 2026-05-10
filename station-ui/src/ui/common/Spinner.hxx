/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <App.hxx>
#include <draw/units/Circle.hxx>
#include <input/InputManager.hxx>

#include <util/consteval_float.hxx>

#include <array>

namespace sui {
	template<
		std::size_t num_segments_v = 9,
		consteval_float radius_v = 25.0f,
		Color color_v = Colors::WHITE
	>
	struct SpinnerImpl {
		static_assert(num_segments_v > 0, "num_segments must be greater than 0");

		template<Color new_color_v = Colors::WHITE>
		consteval decltype(auto) color() const {
			return sui::poof<SpinnerImpl<num_segments_v, radius_v, new_color_v>>();
		}

		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			layout.mMinSize = {};

			// The min size should be the largest region containing all of the balls
			for (auto u = 0; u < num_segments_v; u++) {
				for (auto v = 0; v < num_segments_v; v++) {
					auto max = glm::max(mSegments[u], mSegments[v]) + glm::max(mRadii[u], mRadii[v]);
					auto min = glm::min(mSegments[u], mSegments[v]) - glm::max(mRadii[u], mRadii[v]);

					layout.mMinSize = glm::max(layout.mMinSize, max - min);
				}
			}
			layout.mMinSize.y *= 2.0f;
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			const auto incr = glm::tau<float>() / num_segments_v;
			const auto center = layout.center();
			const auto& in = App::inst().get<InputManager>();
			const auto mouse = in.getMousePosition();

			const auto v2 = glm::vec2{ glm::cos(mTime), glm::sin(mTime) } * static_cast<float>(radius_v);
			const auto p2 = center + v2;

			const auto dt = static_cast<float>(drawing.getDeltaTime().count());
			for (auto i = 0; i < num_segments_v; i++) {
				mTime += dt;
				const float t = glm::sin(mTime * 0.5f) + static_cast<float>(i) * incr + mTime * 0.25f;
				auto v = glm::vec2{ glm::cos(t), glm::sin(t) } * static_cast<float>(radius_v) * glm::lerp(0.75f, 1.0f, glm::cos(mTime * 0.125f));

				const float blend = 1.0f - std::pow(0.5f, dt * 8.0f);
				auto p = center + v;
				if (glm::distance(p, mouse) < radius_v) {
					p = mouse + v;
				}
				if (glm::distance(p, p2) < radius_v) {
					p = p2 + v;
				}
				mSegments[i] = glm::lerp(mSegments[i], p, blend);

				auto r = radius_v / num_segments_v;
				mRadii[i] = glm::lerp(r, 4.0f * r, mHover[i]);
				drawing.draw<sdu::Circle>(mSegments[i], mRadii[i], color_v);
			}
		}

		float mTime = 0.0f;
		std::array<glm::vec2, num_segments_v> mSegments{};
		std::array<float, num_segments_v> mHover{};
		std::array<float, num_segments_v> mRadii{};
		int mOutOfRange = -1;
	};
	static constexpr SpinnerImpl Spinner;
}