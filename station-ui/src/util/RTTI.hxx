/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

/*
 * Lightweight replacement for built-in RTTI.
 *
 * The project prefers explicit type hashes/names over compiler-generated RTTI
 * so it can do "is this actually a Foo?" checks without relying on dynamic_cast
 * or typeid at runtime.
 */

#include "fixed_string.hxx"

#include <memory>
#include <string_view>

#ifndef __FUNCSIG__
#define __FUNCSIG__ __PRETTY_FUNCTION__
#endif

namespace sui::RTTI {
	static consteval uint32_t hash(std::string_view data) {
		// djb2: tiny, deterministic, and fine for compile-time identifiers.
		uint32_t hash = 5381;
		for (const auto& c : data) {
			hash = ((hash << 5) + hash) + c;
		}
		return hash;
	}

	template<typename type_t>
	static consteval std::string_view typeName() { return __FUNCSIG__; }

	template <typename type_t>
	// We hash the compiler's function signature because it includes the concrete type name.
	static consteval uint32_t typeHash() { return hash(__FUNCSIG__); }

	template<typename type_t>
	concept Isable = requires(type_t* a)
	{
		{ a->getTypeHash() } -> std::same_as<uint32_t>;
	};

	template<sui::fixed_string type, Isable type_t>
	static constexpr bool is(type_t* value) {
		return value->getTypeHash() == hash(type.to_view());
	}
	template<typename check_t, Isable type_t>
	static constexpr bool is(type_t* value) {
		return value->getTypeHash() == typeHash<check_t>();
	}
	template<typename check_t, Isable type_t>
	static constexpr check_t* as(type_t* value) {
		if (is<check_t>(value)) {
			// Safe only because the hash check above guarantees the dynamic type matches.
			return reinterpret_cast<check_t*>(value);
		}
		return nullptr;
	}

	template<typename check_t, Isable type_t>
	static constexpr std::shared_ptr<check_t> as_pointer_cast(std::shared_ptr<type_t> value) {
		if (is<check_t>(value.get())) {
			return std::reinterpret_pointer_cast<check_t>(value);
		}
		return nullptr;
	}

	// Utilities for peeling a class type out of a member pointer or member-function pointer.
	// These are useful in bind/member-traits code where the original declaration syntax is noisy.
	template<typename class_t = std::false_type>
	struct extract_type {
		typedef class_t type;

		static constexpr auto is_member_function = false;
		static constexpr auto is_member_variable = false;
	};

	template<typename return_t, typename class_t, typename... args_t>
	struct extract_type<return_t (class_t::*)(args_t...)> {
		typedef class_t type;
		typedef return_t ret;

		static constexpr auto is_member_function = true;
		static constexpr auto is_member_variable = false;
	};

	template<typename return_t, typename class_t, typename... args_t>
	struct extract_type<return_t (class_t::*)(args_t...)const> {
		typedef class_t type;
		typedef return_t ret;

		static constexpr auto is_member_function = true;
		static constexpr auto is_member_variable = false;
	};


	template<typename class_t, typename member_t>
	struct extract_type<member_t class_t::*> {
		using type = class_t;
		using member = member_t;

		static constexpr auto is_member_function = false;
		static constexpr auto is_member_variable = true;
	};
}
