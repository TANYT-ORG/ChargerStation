/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

namespace sui {
	template<typename T>
	struct TypeBlock;

	// Recursive type list that lets callers "search by type" entirely at compile time.
	// This is similar to a tuple, but the access pattern is driven by a predicate instead
	// of an integer index.
	template <typename T, typename... remaining_t>
	struct TypeStorage
	{
		using block_type = TypeBlock<T>;
		using remaining_type = TypeStorage<remaining_t...>;

		block_type mBlock{};
		remaining_type mRemaining;

		template<auto callback>
		constexpr auto& forEach() {
			// callback is evaluated in an if constexpr, so only one branch is instantiated.
			if constexpr (callback(block_type{}))
				return mBlock;
			else
				return mRemaining.template forEach<callback>();
		}
		template<auto callback>
		constexpr auto& forEach() const {
			if constexpr (callback(block_type{}))
				return mBlock;
			else
				return mRemaining.template forEach<callback>();
		}
		static constexpr decltype(auto) staticForEach(auto callback) {
			if constexpr (callback(block_type{}))
				return block_type{};
			else
				return remaining_type::staticForEach(callback);
		}
	};

	template <typename T>
	struct TypeStorage<T>
	{
		using block_type = TypeBlock<T>;
		block_type mBlock{};

		template<auto callback>
		constexpr auto& forEach() {
			if constexpr (callback(block_type{}))
				return mBlock;
			else
				// Returning nullptr is the "not found" sentinel for the recursion base case.
				return nullptr;
		}
		template<auto callback>
		constexpr auto& forEach() const {
			if constexpr (callback(block_type{}))
				return mBlock;
			else
				return nullptr;
		}
		static constexpr decltype(auto) staticForEach(auto callback) {
			if constexpr (callback(block_type{}))
				return block_type{};
			else
				return nullptr;
		}
	};
}
