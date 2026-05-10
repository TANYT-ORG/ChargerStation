/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Buffer.hxx"
#include "Vertex.hxx"

#include <bgfx/bgfx.h>

#include <span>

namespace sui::ro {
	template<typename vertex_t = PosColorVertex>
	struct VertexBuffer : public Buffer {
		using vertex_type = vertex_t;

		VertexBuffer() = default;
		VertexBuffer(const VertexBuffer&) = delete;
		VertexBuffer(VertexBuffer&&) = default;
		~VertexBuffer() {
			if (bgfx::isValid(mVBH)) {
				bgfx::destroy(mVBH);
			}
		}
		explicit VertexBuffer(const std::span<const vertex_t>& vertices) : mVBH{bgfx::createVertexBuffer(bgfx::copy(vertices.data(), vertices.size_bytes()), vertex_t::mLayout)} {}

		void bind(const uint8_t stream = 0) const {
			bgfx::setVertexBuffer(stream, mVBH);
		}
		[[nodiscard]] auto handle() const {
			return mVBH;
		};

		operator bgfx::VertexBufferHandle() const {
			return handle();
		}
	private:
		bgfx::VertexBufferHandle mVBH{};
	};
}