/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <App.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/RectRounded.hxx>
#include <input/InputManager.hxx>
#include <input/MouseInput.hxx>
#include <ui/Bind.hxx>
#include <util/consteval_float.hxx>
#include <util/poof.hxx>

#include <glm/vec2.hpp>

#include <optional>

namespace sui {
	static constexpr float HOVER_ANIM_SPEED = 8.0f;

	struct SegmentedChanged {
		int mOldValue = 0;
		int mValue = 0;
	};

	template<
		consteval_float padding_v = 2.5f,
		typename bind_t = Bind,
		typename member_t = Member
	>
	struct SegmentedImpl {
		using bind_type = bind_t;
		using member_type = member_t;

		template<consteval_float new_padding_v = 2.5f>
		consteval decltype(auto) padding() const {
			return sui::poof<SegmentedImpl<new_padding_v, bind_type, member_type>>();
		}

		template<typename new_bind_t = Bind>
		consteval decltype(auto) that() const {
			return sui::poof<SegmentedImpl<padding_v, new_bind_t, member_type>>();
		}

		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<SegmentedImpl<padding_v, typename Bind::template fn<new_bind_v>, member_type>>();
		}

		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<SegmentedImpl<padding_v, bind_type, new_member_t>>();
		}

		glm::vec2 calcMinSegmentSize(sdu::Drawing& drawing, auto& wrapper) const {
			glm::vec2 result{ 0.0f };

			wrapper.forEach([&](auto& cell) {
				auto lyt = cell.control().layout();
				result = glm::max(result, lyt.mMinSize);
			});

			return glm::vec2{ padding_v } + result + glm::vec2{ padding_v };
		}

		decltype(auto) getValue(auto& state) {
			using int_like_t = std::invoke_result_t<decltype([] {
				if constexpr (std::is_enum_v<typename member_type::value_type>) {
					return std::underlying_type_t<typename member_type::value_type>{};
				} else {
					return typename member_type::value_type{};
				}
			})>;

			return static_cast<int_like_t>(member_type::get(state));
		}

		void setValue(auto& state, auto v) {
			member_type::set(state, static_cast<typename member_type::value_type>(v));
		}

		template<typename wrapper_t>
		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& lyt, wrapper_t& wrapper) {
			const auto minSegment = calcMinSegmentSize(drawing, wrapper);

			lyt.mMinSize = {
				(padding_v + minSegment.x + padding_v) * wrapper_t::num_children,
				padding_v + minSegment.y + padding_v
			};

			float cursor = 0.0f;

			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				cell.control().layout().setPos(lyt.pos() + glm::vec2{ padding_v + cursor, 0.0f });
				cell.control().layout().setSize(minSegment);
				cursor += padding_v + minSegment.x + padding_v;
			});

			wrapper.calcChildLayouts(drawing, state);

			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				auto width = minSegment.x;

				cell.control().layout().setPos(
					glm::vec2{ padding_v } +
					lyt.pos() +
					glm::vec2{ (width + padding_v * 2.0f) * cell_t::index, 0.0f }
				);

				if (getValue(state) == cell_t::index) {
					mSelectionLyt = cell.control().layout();
				}
			});
		}

		template<typename wrapper_t>
		void draw(sdu::Drawing& drawing, auto& state, Layout& lyt, wrapper_t& wrapper) {
			auto minSegment = calcMinSegmentSize(drawing, wrapper);
			minSegment.x = glm::min(minSegment.x, lyt.size().x);

			auto v = getValue(state);
			auto pos = lyt.pos() + glm::vec2{ padding_v };

			Drawing shadow = drawing.derive();

			shadow.draw<sdu::RectRounded>(
				lyt.min() - glm::vec2{ 1.5f },
				lyt.max() + glm::vec2{ 1.5f },
				5.0f,
				Colors::WHITE
			);

#undef TRANSPARENT

			drawing.draw<sdu::Drawing>(
				shadow,
				Colors::BLACK.lerp(Colors::TRANSPARENT, 0.75f)
			);

			drawing.draw<sdu::RectRounded>(
				lyt.min(),
				lyt.max(),
				5.0f,
				Colors::GRAY
			);

			if (mSelectionLyt.has_value()) {
				drawing.draw<sdu::RectRounded>(
					mSelectionLyt->min(),
					mSelectionLyt->max(),
					5.0f,
					Colors::LIGHT_BLUE
				);
			}

			const auto im = App::inst().get<InputManager>();
			const auto mp = im.getMousePosition();

			static constexpr auto N = wrapper_t::num_children;
			const auto width = lyt.size().x / N;

			int hoverIdx = -1;

			for (auto i = 0; i < N; ++i) {
				auto min = lyt.pos() + glm::vec2{ width * i, 0.0f };
				auto max = lyt.pos() + glm::vec2{ width * (i + 1), lyt.size().y };

				if (glm::all(glm::lessThan(min, mp)) and glm::all(glm::greaterThan(max, mp))) {
					hoverIdx = i;
				}
			}

			auto controls = drawing.derive();

			wrapper.forEach([&](auto& cell) {
				cell.control().draw(controls, state);
			});

			drawing.draw<sdu::Drawing>(controls);

			if (hoverIdx >= 0) {
				Region hoverRegion{ glm::vec4{
					lyt.pos() + glm::vec2{ width * hoverIdx, 0.0f },
					lyt.pos() + glm::vec2{ width * (hoverIdx + 1), lyt.size().y }
				} };

				const float blend =
					1.0f -
					std::pow(
						0.5f,
						static_cast<float>(drawing.getDeltaTime().count()) * HOVER_ANIM_SPEED
					);

				if (glm::any(glm::lessThanEqual(mHoverMin, glm::vec2{}))) {
					mHoverMin = hoverRegion.center();
				}

				if (glm::any(glm::lessThanEqual(mHoverMax, glm::vec2{}))) {
					mHoverMax = hoverRegion.center();
				}

				mHoverMin = glm::lerp(mHoverMin, hoverRegion.min(), blend);
				mHoverMax = glm::lerp(mHoverMax, hoverRegion.max(), blend);

				auto mask = drawing.derive(Drawing::Type::MASK);

				mask.draw<sdu::RectRounded>(
					mHoverMin + glm::vec2{ padding_v * 0.75f },
					mHoverMax - glm::vec2{ padding_v * 0.75f },
					5.0f,
					Colors::BLACK
				);

				auto outline = drawing.derive();

				outline.draw<sdu::RectRounded>(
					mHoverMin + glm::vec2{ padding_v * 0.25f },
					mHoverMax - glm::vec2{ padding_v * 0.25f },
					5.0f,
					Colors::WHITE
				);

				drawing.draw<sdu::Drawing>(
					outline,
					Colors::WHITE.lerp(Colors::TRANSPARENT, 0.25f),
					mask
				);
			} else {
				mHoverMin = {};
				mHoverMax = {};
			}
		}

		template<typename event_t>
		void preEventHook(event_t* event, auto& state, Layout& lyt, auto& wrapper) {}

		template<typename event_t, typename layout_t = Layout>
		void on(event_t* event, auto& state, layout_t& lyt, auto& wrapper) {
			preEventHook(event, state, lyt, wrapper);

			using state_t = std::decay_t<decltype(state)>;
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			using binder = bind_type::template binder<event_t, state_t, layout_t, wrapper_t>;

			if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
				binder::on(event, state, lyt, wrapper);
			}
		}

		void preEventHook(MouseButton* event, auto& state, Layout& lyt, auto& wrapper) {
			if (!event->mPressed) {
				return;
			}

			const auto pos = event->mPosition;

			if (not lyt.overlaps(pos)) {
				return;
			}

			const int oldValue = static_cast<int>(getValue(state));

			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				if (cell.control().layout().overlaps(pos)) {
					const int newValue = static_cast<int>(cell_t::index);

					if (newValue == oldValue) {
						return;
					}

					setValue(state, newValue);

					SegmentedChanged changedEvent{
						.mOldValue = oldValue,
						.mValue = newValue
					};

					on(&changedEvent, state, lyt, wrapper);
				}
			});
		}

		void preEventHook(MouseScroll* event, auto& state, Layout& lyt, auto& wrapper) {
			using wrapper_t = std::decay_t<decltype(wrapper)>;

			if (not lyt.overlaps(event->mPosition)) {
				return;
			}

			const int oldValue = static_cast<int>(getValue(state));
			int newValue = oldValue;

			mScroll += event->mScroll.x;

			if (mScroll > 2.5f) {
				mScroll = 0.0f;
				++newValue;
			} else if (mScroll < -2.5f) {
				mScroll = 0.0f;
				--newValue;
			}

			newValue = std::clamp(
				newValue,
				0,
				static_cast<int>(wrapper_t::num_children - 1)
			);

			if (newValue == oldValue) {
				return;
			}

			setValue(state, newValue);

			SegmentedChanged changedEvent{
				.mOldValue = oldValue,
				.mValue = newValue
			};

			on(&changedEvent, state, lyt, wrapper);
		}

		glm::vec2 mHoverMin{};
		glm::vec2 mHoverMax{};
		static inline std::optional<Layout> mSelectionLyt;
		float mScroll = 0.0f;
	};

	static constexpr SegmentedImpl Segmented;
}
