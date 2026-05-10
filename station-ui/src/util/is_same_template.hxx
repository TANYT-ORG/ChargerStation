#pragma once

#include <type_traits>

namespace sui {
	// Source - https://stackoverflow.com/a
	// Posted by YSC, modified by community. See post 'Timeline' for change history
	// Retrieved 2025-11-17, License - CC BY-SA 4.0
	template <class T, class U>
	struct is_same_template : std::is_same<T, U> {};

	template <template<class...> class T, typename... T1, typename... T2>
	struct is_same_template<T<T1...>, T<T2...>> : std::true_type {};

	template <class T, class U>
	using is_same_template_t = is_same_template<T, U>;
	template <class T, class U>
	static constexpr auto is_same_template_v = is_same_template<T, U>::value;
}