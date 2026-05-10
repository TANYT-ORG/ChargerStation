/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "IObserver.hxx"

#include <App.hxx>

#include "Dispatcher.hxx"

using namespace sui;

IObserver::IObserver(const uint32_t eventHash) : mEventHash(eventHash) {
	auto& dispatcher = App::inst().get<Dispatcher>();
	dispatcher.registerObserver(eventHash, this);
}

IObserver::~IObserver() {
	if (App::inst().has<Dispatcher>()) {
		auto& dispatcher = App::inst().get<Dispatcher>();
		dispatcher.unregisterObserver(mEventHash, this);
	}
}
