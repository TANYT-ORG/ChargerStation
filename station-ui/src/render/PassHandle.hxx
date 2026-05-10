#pragma once

#include <cstdint>

namespace sui::ro {
	struct PassHandle {
		uint16_t mValue = UINT16_MAX;

		// ReSharper disable once CppNonExplicitConversionOperator
		operator uint16_t() const { return mValue; }
	};
}