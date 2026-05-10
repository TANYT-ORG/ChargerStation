/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Buffer.hxx"

#include <bgfx/bgfx.h>

#include <span>

namespace sui::ro {
	struct IndexBuffer : public Buffer {
		using index_type = uint16_t;

		IndexBuffer() = default;
		IndexBuffer(IndexBuffer&&) = default;
		IndexBuffer(const IndexBuffer&) = delete;
		~IndexBuffer() {
			if (bgfx::isValid(mIBH)) {
				bgfx::destroy(mIBH);
			}
		}
		explicit IndexBuffer(const std::span<index_type>& indices) : mIBH{ createIndexBuffer(bgfx::makeRef(indices.data(), indices.size_bytes())) }, mSize{ indices.size() } {}

		void bind() const {
			return bgfx::setIndexBuffer(mIBH);
		}
		[[nodiscard]] auto handle() const {
			return mIBH;
		};
		[[nodiscard]] auto size() const {
			return mSize;
		}

		operator bgfx::IndexBufferHandle() const {
			return handle();
		}
	private:
		bgfx::IndexBufferHandle mIBH{};
		std::size_t mSize = 0;
	};
}