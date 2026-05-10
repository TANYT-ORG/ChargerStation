/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "IEvent.hxx"
#include "IObserver.hxx"

#include <util/RTTI.hxx>

#include <util/assert.hxx>

namespace sui {
	template <typename event_t, uint32_t event_hash = RTTI::typeHash<event_t>()>
	struct Observer : public IObserver {
		Observer() : IObserver(event_hash) {}
		~Observer() override = default;

		[[nodiscard]] uint32_t getEventHash() const override {
			return event_hash;
		};

		virtual void onEvent(event_t* event) = 0;

		void handleEvent(IEvent* event) override {
			ASSERT(event != nullptr, "Do not pass nullptr as an event!");
			if (event->getTypeHash() == event_hash) {
				onEvent(RTTI::as<event_t>(event));
			}
		}
	};
}
