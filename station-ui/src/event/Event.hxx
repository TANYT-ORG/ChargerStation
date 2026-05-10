/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "IEvent.hxx"

#include <util/RTTI.hxx>

namespace sui {
	template<typename super_t>
	struct Event : public IEvent {
		~Event() override = default;

		[[nodiscard]] uint32_t getTypeHash() const override {
			return RTTI::typeHash<super_t>();
		}
	};
}
