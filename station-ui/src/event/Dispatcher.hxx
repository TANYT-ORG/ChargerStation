/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "IObserver.hxx"

#include <util/assert.hxx>

#include <set>
#include <shared_mutex>
#include <unordered_map>

namespace sui {
	struct IEvent;

	struct Dispatcher {
		virtual ~Dispatcher() = default;

		void registerObserver(uint32_t eventHash, IObserver* observer);
		void unregisterObserver(uint32_t eventHash, IObserver* observer);

		template<typename event_t>
		void triggerEvent(event_t* event) {
			ASSERT(event != nullptr, "Don't trigger a nullptr event!");
			std::shared_lock lock(mObserversMutex);
			for (auto& observer : mObservers[event->getTypeHash()]) {
				observer->handleEvent(event);
			}
		}

	private:
		std::unordered_map<uint32_t, std::set<IObserver*>> mObservers;
		std::shared_mutex mObserversMutex;
	};
}
