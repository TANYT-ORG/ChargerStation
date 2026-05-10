/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
// ReSharper disable CppNonExplicitConvertingConstructor
#pragma once

#include <glm/vec4.hpp>

#include <bit>

namespace sui {
	struct Color {
		// ReSharper disable once CppNonExplicitConversionOperator
		constexpr operator uint32_t() const { // NOLINT(*-explicit-constructor)
			static_assert(sizeof(Color) == sizeof(uint32_t));
			return std::bit_cast<uint32_t>(*this);
		}
		// ReSharper disable once CppNonExplicitConversionOperator
		constexpr operator glm::vec4() const { // NOLINT(*-explicit-constructor)
			return {
				static_cast<float>(mR) / 255.0f,
				static_cast<float>(mG) / 255.0f,
				static_cast<float>(mB) / 255.0f,
				static_cast<float>(mA) / 255.0f
			};
		}

		uint8_t mR, mG, mB, mA = 0;

		constexpr Color lerp(const Color other, auto t) const {
			return {
				.mR = static_cast<uint8_t>(static_cast<float>(mR) + static_cast<float>(other.mR - mR) * t),
				.mG = static_cast<uint8_t>(static_cast<float>(mG) + static_cast<float>(other.mG - mG) * t),
				.mB = static_cast<uint8_t>(static_cast<float>(mB) + static_cast<float>(other.mB - mB) * t),
				.mA = static_cast<uint8_t>(static_cast<float>(mA) + static_cast<float>(other.mA - mA) * t),
			};
		}

		constexpr Color operator*(const glm::vec4& other) const {
			return Color{
				.mR = static_cast<uint8_t>(static_cast<float>(mR) * other.x),
				.mG = static_cast<uint8_t>(static_cast<float>(mG) * other.y),
				.mB = static_cast<uint8_t>(static_cast<float>(mB) * other.z),
				.mA = static_cast<uint8_t>(static_cast<float>(mA) * other.w),
			};
		}

		template<typename T>
		T as() const {
			return *this;
		}

		static constexpr Color from(const uint32_t color) {
			return std::bit_cast<Color>(color);
		}
	};
	namespace Colors {
		inline static constexpr auto WHITE = Color::from(0xFFFFFFFF);
		inline static constexpr auto GRAY = Color::from(0xFF7F7F7F);
		inline static constexpr auto RED = Color::from(0xFF0000FF);
		inline static constexpr auto GREEN = Color::from(0xFF00FF00);
		inline static constexpr auto YELLOW = Color::from(0xFF00FFFF);
		inline static constexpr auto GIALLO = YELLOW;
		inline static constexpr auto BLUE = Color::from(0xFFFF0000);
		inline static constexpr auto LIGHT_BLUE = Color::from(0xFFFF7A00);
		inline static constexpr auto MEDIUM_SLATE_BLUE = Color::from(0xFFEE687B);
		inline static constexpr auto ORANGE = Color::from(0xFF00A5FF);
		inline static constexpr auto BLACK = Color::from(0xFF000000);
		inline static constexpr auto DEBUG_PURPLE = Color::from(0x443355FF);
#undef TRANSPARENT
		inline static constexpr auto TRANSPARENT = Color::from(0x00000000);
		inline static constexpr auto LAYOUT_RED = Color::from(0x2F0000FF);
	}

	constexpr Color lerp(const Color a, const Color b, auto t) {
		return a.lerp(b, t);
	}

	static_assert(std::is_default_constructible_v<Color>, "Color isn't default constructible");
	static_assert(std::is_trivially_copyable_v<Color>, "Color isn't trivially copyable");
	//static_assert(std::is_trivially_constructible_v<Color>, "Color isn't trivially constructible");
}