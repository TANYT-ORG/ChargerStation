#pragma once

#include <util/assert.hxx>
#include <util/RTTI.hxx>

#define SUI_SOA_DEBUG
#ifdef SUI_SOA_DEBUG
#include <spdlog/spdlog.h>
#endif

#include <array>
#include <bit>
#include <span>
#include <variant>
#include <vector>

namespace sui {
	template<typename type_t, size_t sz>
	struct DynamicArray {
		// Small fixed-capacity container backed by raw bytes.
		// The raw storage avoids default-constructing sz objects up front.
		using value_type = type_t;
		using size_type = size_t;
		using difference_type = std::ptrdiff_t;
		using reference = value_type&;
		using const_reference = const value_type&;
		using pointer = value_type*;
		using const_pointer = const value_type*;

		using iterator = pointer;
		using const_iterator = const_pointer;

		iterator begin() noexcept { return reinterpret_cast<iterator>(mData.data()); }
		iterator end() noexcept { return reinterpret_cast<iterator>(&_at(mSize)); }

		const_iterator begin() const noexcept { return reinterpret_cast<const_iterator>(mData.data()); }
		const_iterator end() const noexcept { return reinterpret_cast<const_iterator>(&_at(mSize)); }

		const_iterator cbegin() const noexcept { return begin(); }
		const_iterator cend() const noexcept { return end(); }


		constexpr decltype(auto) operator[](size_t i) const {
			return at(i);
		}
		constexpr decltype(auto) operator[](size_t i) {
			return at(i);
		}

		constexpr decltype(auto) at(const size_t i) const {
			ASSERT(i < mSize, "Out of bounds");
			return _at(i);
		}
		constexpr decltype(auto) at(const size_t i) {
			ASSERT(i < mSize, "Out of bounds");
			return _at(i);
		}

		constexpr decltype(auto) size() const {
			return mSize;
		}
		constexpr decltype(auto) data() {
			return reinterpret_cast<value_type*>(mData.data());
		}
		constexpr decltype(auto) data() const {
			return reinterpret_cast<const value_type*>(mData.data());
		}

		constexpr decltype(auto) resize(const size_type size) {
			ASSERT(size <= sz, "Exceeded array size");
			mSize = size;
			/*while (mSize > size) {
				erase(end());
			}
			while (mSize < size) {
				emplace_back();
			}
			ASSERT(mSize == size, "Resize failure");*/
		}

		constexpr decltype(auto) emplace_back(auto&&... args) {
			ASSERT(mSize < sz, "Out of bounds");
			// construct_at builds the next element directly in the uninitialized byte buffer.
			std::construct_at(reinterpret_cast<value_type*>(&_at(mSize)), args...);
			mSize++;
			return _at(mSize - 1);
		}

		constexpr iterator erase(iterator pos) {
			ASSERT(pos >= begin() && pos < end(), "Invalid erase position");

			const iterator next = pos + 1;

			// Destroy erased element
			std::destroy_at(pos);

			// Move tail left
			for (iterator it = next; it != end(); ++it) {
				std::construct_at(it - 1, std::move(*it));
				std::destroy_at(it);
			}

			--mSize;
			return pos;
		}

		decltype(auto) expose() const {
			static_assert(sizeof(std::array<type_t, sz>) == sizeof(mData));
			return *reinterpret_cast<const std::array<type_t, sz>*>(&mData);
		}

		std::span<const value_type> to_span() const {
			return *reinterpret_cast<const std::array<const value_type, sz>*>(&mData);
		}

		std::array<std::byte, sz * sizeof(value_type)> mData;
		size_t mSize = 0;

	private:
		constexpr decltype(auto) _at(const size_t i) const {
			return *std::bit_cast<const value_type*>(mData.data() + i * sizeof(value_type));
		}
		constexpr decltype(auto) _at(const size_t i) {
			return *std::bit_cast<value_type*>(mData.data() + i * sizeof(value_type));
		}
	};

	// Special vector/array wrapper
	// Stores up to prealloc elements inline, then transparently falls back to std::vector.
	// This is similar to a "small vector" optimization.
	template<typename type_t, size_t prealloc = 4>
	struct StackOptimizedArray {
		using value_type = type_t;
		using size_type = size_t;
		using difference_type = std::ptrdiff_t;
		using reference = value_type&;
		using const_reference = const value_type&;
		using pointer = value_type*;
		using const_pointer = const value_type*;

		using iterator = pointer;
		using const_iterator = const_pointer;

		iterator begin() noexcept { return std::visit([](auto& data) {
			return data.data();
		}, mData); }
		iterator end() noexcept { return std::visit([](auto& data) {
			return data.data() + data.size();
		}, mData); }

		const_iterator begin() const noexcept { return std::visit([](auto& data) {
			return data.data();
		}, mData); }
		const_iterator end() const noexcept { return std::visit([](auto& data) {
			return data.data() + data.size();
		}, mData); }

		const_iterator cbegin() const noexcept { return begin(); }
		const_iterator cend() const noexcept { return end(); }

		using static_type = DynamicArray<value_type, prealloc>;
		using dynamic_type = std::vector<value_type>;

		constexpr decltype(auto) operator[](const size_t i) const {
			return at(i);
		}
		constexpr decltype(auto) operator[](const size_t i) {
			return at(i);
		}

		constexpr decltype(auto) at(size_t i) const {
			return std::visit([i](auto& data) -> const type_t& {
				return data.at(i);
			}, mData);
		}
		constexpr decltype(auto) at(size_t i) {
			return std::visit([i](auto& data) -> type_t& {
				return data.at(i);
			}, mData);
		}

		constexpr decltype(auto) emplace_back(auto&&... args) {
			// When the inline buffer fills up, migrate the existing elements into a vector.
			if (std::holds_alternative<static_type>(mData)) {
				if (size() >= prealloc) {
					auto static_data = std::get<static_type>(mData).expose();
					mData.template emplace<dynamic_type>(static_data.begin(), static_data.end());
				}
			}

			return std::visit([args...](auto& data) {
				return data.emplace_back(args...);
			}, mData);
		}

		constexpr decltype(auto) size() const {
			return std::visit([](auto& data) -> size_t {
				return data.size();
			}, mData);
		}
		constexpr decltype(auto) size() {
			return std::visit([](auto& data) -> size_t {
				return data.size();
			}, mData);
		}

		constexpr decltype(auto) reserve(size_t sz) {
			if (sz > prealloc) {
				if (not std::holds_alternative<dynamic_type>(mData)) {
					mData.template emplace<dynamic_type>();
					// The warnings are intentional: this container exists to avoid heap churn, so
					// unexpectedly crossing the inline capacity is useful performance information.
					spdlog::warn("sui::soa<{},{}> heap allocated, consider adjusting prealloc if this happens frequently!", RTTI::typeName<type_t>(), prealloc);
					spdlog::warn("warning details: sz > prealloc ({} > {})", sz, prealloc);
				}
			}
			if (std::holds_alternative<dynamic_type>(mData)) {
				dynamic_type& dyn = std::get<dynamic_type>(mData);
				if (dyn.capacity() < sz) {
					spdlog::warn("sui::soa<{},{}> dynamic capacity was too small and heap allocated.", RTTI::typeName<type_t>(), prealloc);
					spdlog::warn("Maybe consider a different allocation strategy? Talk to Mike if things get slow.");
					spdlog::warn("warning details: sz > prealloc ({} > {})", sz, prealloc);
					dyn.reserve(sz);
				}
			}
		}

		constexpr decltype(auto) resize(size_type sz) {
			return std::visit([sz](auto& data) -> void {
				return data.resize(sz);
			}, mData);
		}

		constexpr decltype(auto) data() {
			return std::visit([](auto& data) -> type_t* {
				return data.data();
			}, mData);
		}
		constexpr decltype(auto) data() const {
			return std::visit([](auto& data) -> const type_t* {
				return data.data();
			}, mData);
		}

		constexpr std::span<const value_type> to_span() {
			if (std::holds_alternative<static_type>(mData)) {
				return { std::get<static_type>(mData).to_span() };
			}
			return { std::get<dynamic_type>(mData) };
		}
		/*constexpr std::span<value_type> to_span() const {
			if (std::holds_alternative<static_type>(mData)) {
				return { std::get<static_type>(mData).to_span() };
			}
			auto& vec = std::get<dynamic_type>(mData);
			return { vec.data(), vec.size() };
		}*/

		std::variant<static_type, dynamic_type> mData = static_type{};
	};

	template<typename type_t, size_t prealloc = 4>
	using soa = StackOptimizedArray<type_t, prealloc>;
}
