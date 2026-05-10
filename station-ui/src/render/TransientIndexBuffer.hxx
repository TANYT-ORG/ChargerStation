#pragma once

#include "Buffer.hxx"

#include <util/assert.hxx>

#include <bgfx/bgfx.h>

#include <cstdint>
#include <span>

namespace sui::ro {
	struct TransientIndexBuffer : public Buffer {
		using index_type = uint16_t;

		TransientIndexBuffer() = default;
		TransientIndexBuffer(TransientIndexBuffer&&) = default;
		TransientIndexBuffer(const TransientIndexBuffer&) = delete;
		~TransientIndexBuffer() = default;

		explicit TransientIndexBuffer(const std::span<const index_type>& indices) {
			ASSERT(bgfx::getAvailTransientIndexBuffer(indices.size()));

			// I can't stop thinking about my thoughts, for better or worse. Anyway, this code is like a written
			// form of thoughts modeled by the changing of bits in a computer. This code shows the complete story,
			// front to back, nothing cut out. You can form complete mental models of every piece of the code and then
			// write code just by thinking and typing it. Much like writing English or any other language. This is why
			// I like writing C++, and this is what you lose with modern languages like JavaScript and such. Too much
			// random shit to obfuscate what's really happening. And for what? To make some things more convenient than
			// others? I truly don't understand, and that's what I want to fix.
			bgfx::allocTransientIndexBuffer(&mTIB, indices.size());
			std::memcpy(mTIB.data, indices.data(), indices.size_bytes());
		}

		[[nodiscard]] auto handle() const {
			return mTIB.handle;
		};
		void bind() const {
			return bgfx::setIndexBuffer(&mTIB);
		}
		[[nodiscard]] auto size() const {
			return mSize;
		}

		operator const bgfx::TransientIndexBuffer&() const {
			return mTIB;
		}
		operator const bgfx::TransientIndexBuffer*() const {
			return std::addressof(mTIB);
		}
	private:
		bgfx::TransientIndexBuffer mTIB{};
		std::size_t mSize = 0;
	};
}