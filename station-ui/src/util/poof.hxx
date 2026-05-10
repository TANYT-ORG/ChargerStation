#pragma once

namespace sui {
	// Poof you have a T.
	// Be careful how you use this one! It doesn't matter how this function is defined,
	// you just get a T but not really, you can never know.
	// This function exists so that I can create consteval instances of types to mutate type information
	// while still just passing around meaningless constexpr objects at compile time. The
	// idea is that maybe this will save the compiler some heap space when building the code.
	//
	// Ok I'm thinking about making this well defined so it doesn't cause problems lol...
	// sui::poof<T>() gives you an instance of T located somewhere either on the stack or in program static storage
	// lol close enough but like just look at the code man... don't change it!!! unless u know what ur doing :)
	template<typename T>
	consteval decltype(auto) poof() {
		static constexpr T inst;
		return inst;
	}

	template<typename holding_t>
	struct holder {
		using holding_type = std::decay_t<holding_t>;
	};
	// Holds a type in a lambda return type
	template<typename T>
	consteval decltype(auto) hold() {
		return poof<holder<T>>();
	}

	// Get the type back from a held type in an object
	template<auto held_v>
	using drop = std::decay_t<decltype(held_v)>::holding_type;
}