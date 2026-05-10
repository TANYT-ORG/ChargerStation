#pragma once

#include <util/poof.hxx>

namespace sui {
	template<typename implementation_t = void, auto built_by_v = nullptr>
	struct Builder {
		// Builder is a compile-time adapter: build() returns another wrapper/configuration type
		// rather than constructing a runtime object.
		static constexpr bool building = built_by_v != nullptr; //not std::is_same_v<built_by_t, void>;

		// This must stay a non-static member so the "current builder type" remains part of
		// overload resolution and template substitution.
		consteval decltype(auto) build() const {
			return built_by_v.template implements<implementation_t>();
		}
	};
	template<template<auto built_by_v> typename implementation_t>
	struct ImplBuiltBy {
		template<auto new_built_by_v>
		// Rebind an implementation template to the control/builder that owns it.
		consteval decltype(auto) built_by() const {
			return sui::poof<implementation_t<new_built_by_v>>();
		}
	};
}
