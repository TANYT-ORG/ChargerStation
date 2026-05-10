/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <ui/controls/pressable/Button.hxx>
#include <ui/controls/container/SwitchContainer.hxx>
#include <ui/controls/common/Icon.hxx>
#include <ui/util/Bind.hxx>

#include <cstdint>

namespace sui {
	enum struct PlayingState : uint8_t {
		PAUSED = 0,
		PLAYING = 1,
	};

	static constexpr auto PlaybackButtonImpl = Control.of(Button).with<[] {
		return Control.of(SwitchContainer).with<[] {
			return Control.of(Icon.icon<Icons::PLAY>());
		}>().with<[] {
			return Control.of(Icon.icon<Icons::PAUSE>());
		}>();
	}>();

	template<typename member_t = Member>
	struct PlaybackButtonBuilder {
		using member_type = member_t;
		using member_value_type = member_type::value_type;
		static_assert(std::is_same_v<PlayingState, member_value_type>, "Member type is not a sui::PlayingState!");

		[[nodiscard]] consteval decltype(auto) build() const {
			return PlaybackButtonImpl;
		}
	};
	static constexpr PlaybackButtonBuilder<> PlaybackButton{};
}