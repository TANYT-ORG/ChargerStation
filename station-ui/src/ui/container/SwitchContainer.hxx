/*
 * (c) Michael Gorney William Chieng 2025
 * I wrote all ts br*h it's mine
 * Not anymore :)
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/Rect.hxx>
#include <spatial/Layout.hxx>
#include <ui/Bind.hxx>
#include <util/poof.hxx>

namespace sui {
	using namespace sdu;
	static constexpr float SWITCH_ANIM_SPEED = 8.0f;

	template<bool horizontal_v = true, bool animate_v = true, typename member_t = Member>
	struct SwitchContainerImpl {
		using member_type = member_t;

		template<auto member_v, typename new_member_t = Member::var<member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<SwitchContainerImpl<horizontal_v,animate_v,new_member_t>>();
		}
		template<auto new_horizontal_v>
		consteval decltype(auto) set_horizontal() const {
			return sui::poof<SwitchContainerImpl<new_horizontal_v,animate_v,member_t>>();
		}
		template<auto new_animate_v>
		consteval decltype(auto) animate() const {
			return sui::poof<SwitchContainerImpl<horizontal_v,new_animate_v,member_t>>();
		}
		[[nodiscard]] consteval decltype(auto) horizontal() const {
			return set_horizontal<true>();
		}
		[[nodiscard]] consteval decltype(auto) vertical() const {
			return set_horizontal<false>();
		}

		decltype(auto) getValue(auto& state) {
			// If the type is an enum, use the underlying type (usually int, but could be diff) otherwise just use the type normally.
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

		void calcLayout(Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			static constexpr auto ct = wrapper_t::num_children;

			wrapper.calcChildLayouts(drawing, state);

			wrapper.forEach([&](auto& cell) {
				layout.mMinSize = glm::max(layout.mMinSize, cell.layout().mMinSize);
			});

			Region maxRegion;
			maxRegion.setMin({ layout.min().x - (layout.size().x * ct), layout.min().y - (layout.size().y * ct) });
			maxRegion.setMax({ layout.max().x + (layout.size().x * ct), layout.max().y + (layout.size().y * ct)});

			if (maxRegion.area() > 0.0f) {
				wrapper.forEach([&](auto& cell) {
					auto& control = cell.control();
					auto& lyt = control.layout();

					lyt.setMaxRegion(maxRegion);
				});
			}

			const float blend = 1.0f - std::pow(0.5f, static_cast<float>(drawing.getDeltaTime().count()) * SWITCH_ANIM_SPEED);
			auto state_index = getValue(state);
			const auto offset = static_cast<float>(state_index) * (horizontal_v ? layout.size().x : layout.size().y);
			mOffset = std::lerp(mOffset, offset, blend);

			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				using props_t = cell_t::properties_type;
				static_assert(not glm::any(props_t::shrink_value), "SwitchContainer only supports normal cells without properties (E.g. you cannot use Shrink with it)");

				auto& lyt = cell.layout();

				lyt.setPos(layout.pos());
				if constexpr (horizontal_v) {
					lyt.setPosX((lyt.pos().x + (static_cast<float>(cell_t::index) * layout.size().x)) - mOffset);
				}
				else {
					lyt.setPosY((lyt.pos().y + (static_cast<float>(cell_t::index) * layout.size().y)) - mOffset);
				}
				lyt.setSize(layout.size());
			});
		}

		void draw(Drawing& drawing, auto& state, auto& layout, auto& wrapper) {
			if constexpr (animate_v) {
				auto mask = drawing.derive(Drawing::Type::MASK);
				mask.draw<Rect>(glm::vec2{}, mask.getResolution(), Colors::BLACK);
				mask.draw<Rect>(layout.min(), layout.max(), Colors::WHITE);

				auto controls = drawing.derive();
				wrapper.forEach([&](auto& cell) {
					if (cell.layout().overlaps(layout))
						cell.control().draw(controls, state);
				});

				drawing.draw<Drawing>(controls, mask);
			} else {
				wrapper.forEach([&](auto& cell) {
					if (cell.layout().overlaps(layout))
						cell.control().draw(drawing, state);
				});
			}
		}

		float mOffset = 0.0f;
	};
	static constexpr SwitchContainerImpl<> SwitchContainer;
}