/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "IndexBuffer.hxx"
#include "Vertex.hxx"
#include "VertexBuffer.hxx"

#include <optional>

namespace sui::ro {
	template<typename vb_t = VertexBuffer<PosColorVertex>, typename ib_t = IndexBuffer>
	struct Mesh {
		using vb_type = vb_t;
		using ib_type = ib_t;
		using vertex_type = vb_type::vertex_type;
		using index_type = ib_type::index_type;

		Mesh(auto&& vertexBuffer, auto&& indexBuffer) : mVertexBuffer{ std::forward<decltype(vertexBuffer)>(vertexBuffer) }, mIndexBuffer{ indexBuffer } {}
		Mesh(auto&& vertexBuffer) : mVertexBuffer{ std::forward<decltype(vertexBuffer)>(vertexBuffer) } {}
		Mesh() = default;
		Mesh(const Mesh&) = delete;
		Mesh(Mesh&&) = default;
		~Mesh() = default;

		void bind() const {
			if (mVertexBuffer.has_value()) {
				mVertexBuffer->bind();
			}
			if (mIndexBuffer.has_value()) {
				mIndexBuffer->bind();
			}
		}

		const std::optional<vb_type>& getVertexBuffer() const { return mVertexBuffer; }
		const std::optional<ib_type>& getIndexBuffer() const { return mIndexBuffer; }
	private:
		std::optional<vb_type> mVertexBuffer{};
		std::optional<ib_type> mIndexBuffer{};
	};
	using mesh_bind_fn = std::function<void()>;
}