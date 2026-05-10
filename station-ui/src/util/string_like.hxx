#pragma once

#include <util/fixed_string.hxx>

#include <string>

namespace sui {
	template<typename type_t>
	concept StringLike = requires(type_t& a) {
		{ a } -> std::convertible_to<std::string>;
	} or requires(type_t& a) {
		{ a } -> std::convertible_to<const char*>;
	} or requires(type_t& a) {
		{ a } -> std::convertible_to<std::string_view>;
	};
}