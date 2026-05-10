#pragma once

#include "Buffer.hxx"
#include "Vertex.hxx"

#include <util/assert.hxx>

#include <span>

namespace sui::ro {
	template<typename vertex_t = PosColorVertex>
	struct TransientVertexBuffer : public Buffer {
		using vertex_type = vertex_t;

		TransientVertexBuffer() = default;
		TransientVertexBuffer(const TransientVertexBuffer&) = delete;
		TransientVertexBuffer(TransientVertexBuffer&&) = default;
		~TransientVertexBuffer() = default;

		explicit TransientVertexBuffer(const std::span<const vertex_t>& vertices) {
			ASSERT(bgfx::getAvailTransientVertexBuffer(vertices.size(), vertex_type::mLayout));

			// "This is your brain on drugs"
			// No, this is MY brain on drugs
			bgfx::allocTransientVertexBuffer(&mTVB, vertices.size(), vertex_type::mLayout);
			std::memcpy(mTVB.data, vertices.data(), vertices.size_bytes());
		}

		void bind(const uint8_t stream = 0) const {
			bgfx::setVertexBuffer(stream, &mTVB);
		}
		[[nodiscard]] auto handle() const {
			return mTVB.handle;
		};

		operator const bgfx::TransientVertexBuffer&() const {
			return mTVB;
		}
		operator const bgfx::TransientVertexBuffer*() const {
			return std::addressof(mTVB);
		}
	private:
		bgfx::TransientVertexBuffer mTVB{};
	};
}