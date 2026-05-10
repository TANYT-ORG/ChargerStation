#pragma once

#ifdef SUI_PLATFORM_ANDROID
struct consteval_float {
    constexpr consteval_float(float val) : mVal{val} {}

    constexpr operator float() const {
        return mVal;
    }

    float mVal = 0.0f;
};
#else
using consteval_float = float;
#endif