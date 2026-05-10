/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <util/RTTI.hxx>

namespace sui {
	template <typename handler_t, typename event_t, typename state_t, typename layout_t, typename wrapper_t>
	concept HandlesEvent = requires(handler_t& handler, event_t* event, state_t& state, layout_t& layout, wrapper_t& wrapper) {
		{ handler_t::on(event, state, layout, wrapper) };
	};

	template <typename handler_t, typename event_t, typename state_t, typename layout_t, typename wrapper_t>
	concept IsBadHandler = requires(handler_t& handler, event_t* event, state_t& state, layout_t& layout, wrapper_t& wrapper) {
		{ handler.on(event, state, layout, wrapper) };
	};

	template<auto fn_v>
	struct LambdaHandler {
		template<typename event_t, typename state_t, typename layout_t, typename wrapper_t>
		static void on(event_t* event, state_t& state, layout_t& layout, wrapper_t& wrapper)
		requires requires {
			fn_v(event, state, layout, wrapper);
		} {
			fn_v(event, state, layout, wrapper);
		}
	};

	template<typename binding_t, typename event_t, typename state_t, typename layout_t, typename wrapper_t>
	struct Binder {
		static constexpr bool handles = HandlesEvent<binding_t, event_t, state_t, layout_t, wrapper_t>;
		static constexpr bool bad = IsBadHandler<binding_t, event_t, state_t, layout_t, wrapper_t>;

		template<typename next_t>
		using type = std::conditional_t<
			handles,
			binding_t,
			typename next_t::template binder<event_t, state_t, layout_t, wrapper_t>
		>;

		// Only enforce this when we DO NOT handle the event
		static_assert(handles || !bad,
			"Event handler functions MUST be static! Their objects do NOT exist at runtime!"
		);
	};

	template<typename binding_t, typename... binding_ts>
	struct BindImpl {
		using next_type = BindImpl<binding_ts...>;

		template<typename new_binding_t>
		using handler = BindImpl<new_binding_t, binding_t, binding_ts...>;

		template<auto fn_v>
		using fn = handler<LambdaHandler<fn_v>>;

		template<typename event_t, typename state_t, typename layout_t, typename wrapper_t>
		using binder = Binder<binding_t, event_t, state_t, layout_t, wrapper_t>::template type<next_type>;
	};

	template<>
	struct BindImpl<void> {
		using next_type = void;

		template<typename binding_t>
		using handler = BindImpl<binding_t, void>;

		template<auto fn_v>
		using fn = handler<LambdaHandler<fn_v>>;

		template<typename event_t, typename state_t, typename layout_t, typename wrapper_t>
		using binder = std::nullptr_t;
	};

	using Bind = BindImpl<void>;
	using Binds = Bind;

	template<auto member_ptr>
	struct MemberImpl {
		static constexpr auto valid = true;

		template<auto new_member_ptr>
		using var = MemberImpl<new_member_ptr>;

		using binding_type = decltype(member_ptr);
		using extracted_type = RTTI::extract_type<binding_type>;
		using type = extracted_type::type;
		using value_type = extracted_type::member;
		static_assert(extracted_type::is_member_variable, "Member pointer binding with incorrect binding type...");
		static constexpr value_type type::* bound_member = member_ptr;

		static value_type& get(type& obj) {
			return obj.*bound_member;
		}
		static void set(type& obj, auto value) {
			obj.*bound_member = static_cast<value_type>(value);
		}
	};
	template<>
	struct MemberImpl<nullptr> {
		static constexpr auto valid = false;

		using value_type = void;

		template<auto new_member_ptr>
		using var = MemberImpl<new_member_ptr>;
	};

	using Member = MemberImpl<nullptr>;
}
