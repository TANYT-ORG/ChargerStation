/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "RTTI.hxx"

#include <util/assert.hxx>

namespace sui {
	struct HashedType {
		constexpr HashedType(const uint32_t hash = RTTI::typeHash<HashedType>()) : mHash(hash) {
			ASSERT(valid(), "HashedType not properly initialized!");
		}
		virtual ~HashedType() = default;

		constexpr bool valid() const {
			return mHash != 0 && mHash != RTTI::typeHash<HashedType>();
		}
		constexpr virtual uint32_t getTypeHash() const {
			ASSERT(valid(), "HashedType was not properly initialized!");
			return mHash;
		}

	private:
		uint32_t mHash = 0;
	};
}