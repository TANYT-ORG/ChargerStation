/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "Dispatcher.hxx"

#include "IObserver.hxx"

#include <mutex>

using namespace sui;

void Dispatcher::registerObserver(uint32_t eventHash, IObserver* observer) {
	std::unique_lock lock(mObserversMutex);
	mObservers[eventHash].emplace(observer);
}

void Dispatcher::unregisterObserver(uint32_t eventHash, IObserver* observer) {
	std::unique_lock lock(mObserversMutex);
	mObservers[eventHash].erase(observer);
}

