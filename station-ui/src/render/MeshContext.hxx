#pragma once

#include "Mesh.hxx"
#include "TransientIndexBuffer.hxx"
#include "TransientVertexBuffer.hxx"

#include <Color.hxx>
#include <util/assert.hxx>

#include <array>
#include <bit>
#include <cstddef>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <unordered_map>
#include <vector>

namespace sui::ro {
	namespace detail {
		template<typename T>
		struct is_transient_vertex_buffer : std::false_type {};

		template<typename vertex_t>
		struct is_transient_vertex_buffer<TransientVertexBuffer<vertex_t>> : std::true_type {};

		template<typename T>
		struct is_transient_index_buffer : std::false_type {};

		template<>
		struct is_transient_index_buffer<TransientIndexBuffer> : std::true_type {};
	}

	template<typename mesh_t = Mesh<>, size_t prealloc = 4>
	struct MeshContext {
		using mesh_type = mesh_t;
		using vertex_type = mesh_type::vertex_type;
		using index_type = mesh_type::index_type;

		explicit MeshContext(size_t sz = prealloc) {
			reserve(sz);
		}

		void reserve(const size_t vertexCount, const size_t indexCount = 0) {
			mVertices.reserve(vertexCount);
			mIndices.reserve(indexCount > 0 ? indexCount : vertexCount);
		}

		constexpr void vertex(auto&&... args) {
			index(vertexOnly(std::forward<decltype(args)>(args)...));
		}

		[[nodiscard]] index_type vertexOnly(auto&&... args) {
			ASSERT(mVertices.size() <= std::numeric_limits<index_type>::max());
			mVertices.emplace_back(std::forward<decltype(args)>(args)...);
			return static_cast<index_type>(mVertices.size() - 1);
		}

		void index(const index_type idx) {
			mIndices.emplace_back(idx);
		}

		[[nodiscard]] index_type uniqueVertex(const vertex_type& vertex) {
			static_assert(std::is_trivially_copyable_v<vertex_type>, "MeshContext::uniqueVertex requires trivially copyable vertices");
			auto& uniqueVertices = ensureUniqueVertices();
			const auto [it, inserted] = uniqueVertices.emplace(VertexKey{vertex}, 0);

			if (inserted) {
				const auto idx = vertexOnly(vertex);
				it->second = idx;
				return idx;
			}
			return it->second;
		}

		void indexedUnique(const vertex_type& vertex) {
			index(uniqueVertex(vertex));
		}

		std::optional<mesh_type> end() const {
			if constexpr (detail::is_transient_vertex_buffer<typename mesh_type::vb_type>::value) {
				if (bgfx::getAvailTransientVertexBuffer(vertices().size(), vertex_type::mLayout) < vertices().size()) {
					return std::nullopt;
				}
			}

			if constexpr (detail::is_transient_index_buffer<typename mesh_type::ib_type>::value) {
				if (bgfx::getAvailTransientIndexBuffer(indices().size()) < indices().size()) {
					return std::nullopt;
				}
			}

			return mesh_type{ vertices(), indices() };
		}

		std::span<vertex_type> vertices() {
			return mVertices;
		}
		std::span<const vertex_type> vertices() const {
			return mVertices;
		}
		std::span<index_type> indices() {
			return mIndices;
		}
		std::span<const index_type> indices() const {
			return mIndices;
		}

		std::vector<vertex_type> mVertices{};
		std::vector<index_type> mIndices{};
		Color mColor = Colors::WHITE;
	private:
		struct VertexKey {
			std::array<std::byte, sizeof(vertex_type)> mBytes{};

			explicit VertexKey(const vertex_type& vertex) : mBytes{ std::bit_cast<std::array<std::byte, sizeof(vertex_type)>>(vertex) } {}

			[[nodiscard]] bool operator==(const VertexKey&) const = default;
		};

		struct VertexKeyHasher {
			[[nodiscard]] size_t operator()(const VertexKey& key) const {
				size_t hash = 1469598103934665603ull;
				for (const auto byte : key.mBytes) {
					hash ^= static_cast<size_t>(byte);
					hash *= 1099511628211ull;
				}
				return hash;
			}
		};

		using unique_vertex_map_type = std::unordered_map<VertexKey, index_type, VertexKeyHasher>;

		unique_vertex_map_type& ensureUniqueVertices() {
			if (not mUniqueVertices.has_value()) {
				mUniqueVertices.emplace();
				mUniqueVertices->reserve(mVertices.size() + 1);

				for (index_type i = 0; i < mVertices.size(); ++i) {
					mUniqueVertices->emplace(VertexKey{mVertices[i]}, i);
				}
			}

			return mUniqueVertices.value();
		}

		std::optional<unique_vertex_map_type> mUniqueVertices{};
	};
}
