/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <cstdint>

namespace sui {
	struct IEvent {
		virtual ~IEvent() = default;
		[[nodiscard]] virtual uint32_t getTypeHash() const = 0;
	};
}
