/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <cstdint>

namespace sui {
	struct IEvent;
	struct IObserver {
		explicit IObserver(uint32_t eventHash);
		virtual ~IObserver();

		[[nodiscard]] virtual uint32_t getEventHash() const = 0;
		virtual void handleEvent(IEvent* event) {};

	private:
		uint32_t mEventHash = 0;
	};
}
