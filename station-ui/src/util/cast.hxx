#pragma once

#include <bit>
#include <type_traits>

// Cool little casts from https://youtu.be/SmlLdd1Q2V8
// I'd watch the video to know what kinds of casts to use when
// (and which you should probably never use!)
namespace sui {
	// To explicitly cast using the implicit conversion operator
	template<typename type_t>
	constexpr type_t implicit_cast(std::type_identity_t<type_t> val) {
		return val;
	}

	// To reinterpret source_t's data as cast_t
	// (literally std::bit_cast)
	template<typename cast_t, typename source_t>
	constexpr cast_t pun_cast(const source_t& val) {
		return std::bit_cast<cast_t>(val);
	}

	// Magic public cast to expose private class members
	// Avoid using this, but its fun lol
	template<typename M, typename secret_t>
	struct public_cast_t {
		static inline M m{};
	};
	template<typename secret_t, auto M>
	struct access {
		static const inline auto m = public_cast_t<decltype(M), secret_t>::m = M;
	};
	template<typename secret_t, auto M>
	auto public_cast(const auto& val) {
		using access_t = struct access<secret_t, M>;
		return val.*public_cast_t<decltype(M), secret_t>::m;
	}
}