#pragma once

#ifdef LIBASSERT_STATIC_DEFINE
#include <libassert/assert.hpp>
#else
#include <spdlog/spdlog.h>
#include <cassert>

namespace sui::debug {
	inline void breakpoint() {
#ifdef SUI_PLATFORM_WINDOWS
		__debugbreak();
#else
		__builtin_trap();
#endif
	}
	inline constexpr void assertion(const bool condition, auto... args) {
		if (std::is_constant_evaluated()) {
			return;
		}
		if (not condition) {
			if constexpr (sizeof...(args) > 0) {
				spdlog::error(std::forward<decltype(args)>(args)...);
			}
			breakpoint();
		}
	}
}

#define DEBUG_ASSERT(condition, ...) assert(condition)
#define ASSERT(condition, ...) sui::debug::assertion((condition))
#define ASSUME(...)
#define PANIC(...)
#define UNREACHABLE(...)
#define DEBUG_ASSERT_VAL(...)
#define ASSUME_VAL(...)
#define ASSERT_VAL(...)
#endif
