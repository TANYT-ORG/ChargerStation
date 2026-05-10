/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <util/assert.hxx>
#include <Color.hxx>

#include <bgfx/bgfx.h>
#include <glm/vec2.hpp>

#include <memory>

#ifdef DEBUG
#define REL_CONST
#else
#define REL_CONST const
#endif

// ro - render objects
namespace sui::ro {
	struct Camera;
	struct FrameBuffer;
	struct RenderTarget;

	struct View {
		enum struct Mode {
			DYNAMIC, // If you can just let the GPU figure out how to draw stuff
			SEQUENTIAL // If you want to draw things sequentially (e.g. like a UI drawing)
		};
		explicit View(const bgfx::ViewId id = 0) : mId(id) { DEBUG_ASSERT(id < 256); }

		[[nodiscard]] bgfx::ViewId getId() const { return mId; }

		void clear(uint16_t flags = BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, uint32_t rgba = Colors::DEBUG_PURPLE, float depth = 1.0f, uint8_t stencil = 0) const;
		void setRect(glm::vec2 pos, glm::vec2 size) const;
		void setRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height) const;
		void setTransform(const Camera& camera) const;
		void setFrameBuffer(const FrameBuffer& frameBuffer) const;
		void setRenderTarget(const std::shared_ptr<RenderTarget>& target) const;
		void setRenderTarget(const std::weak_ptr<RenderTarget>& target) const;
		void setMode(Mode mode) const;
		void bind() const;
		void submit(bgfx::ProgramHandle shader) const;
		void setName(std::string_view name) REL_CONST;
		[[nodiscard]] std::string_view name() const {
#ifdef DEBUG
			return mName;
#else
			return "N/A";
#endif
		}

		[[nodiscard]] View next() const;
	private:
		bgfx::ViewId mId{};
#ifdef DEBUG
		std::string mName{};
#endif
	};
}