/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Mesh.hxx"
#include "RenderGraph.hxx"
#include "RenderResources.hxx"
#include "RenderTargetPool.hxx"

#include <event/Observer.hxx>
#include <event/events/WindowResizeEvent.hxx>

#include <util/assert.hxx>
#include <util/RTTI.hxx>

#include <glm/vec2.hpp>

#include <chrono>

namespace sui::ro {
	struct RenderTarget;
}

namespace sui {
	struct App;
	struct Window;

	struct Renderer : Observer<WindowResizeEvent> {
		// Standard bgfx state used for rendering draws
		static constexpr auto gBgfxState = 0
				| BGFX_STATE_WRITE_RGB
				| BGFX_STATE_WRITE_A
				| BGFX_STATE_DEPTH_TEST_ALWAYS
				| BGFX_STATE_MSAA
				| BGFX_STATE_PT_TRISTRIP
				| BGFX_STATE_BLEND_ALPHA;

		explicit Renderer(App& app, Window& surface);
		~Renderer() override;

		void beginFrame();
		void endFrame();

		void drawDebugInfo();
		void drawDebugText(uint16_t x, uint16_t y, std::string_view text, uint16_t c = 0x0F);

		[[nodiscard]] glm::vec2 getResolution() const;
		[[nodiscard]] glm::vec4 getSafeArea() const;
		[[nodiscard]] glm::vec2 getRenderScale() const;
		[[nodiscard]] float getDisplayScale() const;
		[[nodiscard]] auto getDeltaTime() const { return mDeltaTime; }
		[[nodiscard]] auto getFPS() const { return mActualFPS; }

		auto& resources() {
			ASSERT(mResources.has_value());
			return mResources.value();
		}
		[[nodiscard]] const auto& resources() const {
			ASSERT(mResources.has_value());
			return mResources.value();
		}
		auto& graph() {
			ASSERT(mGraph.has_value());
			return mGraph.value();
		}
		[[nodiscard]] const auto& graph() const {
			ASSERT(mGraph.has_value());
			return mGraph.value();
		}
		auto& targetPool() {
			return mTargetPool;
		}
		[[nodiscard]] const auto& targetPool() const {
			return mTargetPool;
		}
		[[nodiscard]] std::shared_ptr<ro::RenderTarget> getDisplayTarget();

		void onEvent(WindowResizeEvent* event) override;
	private:
		App& mApp;
		Window& mSurface;

		std::chrono::time_point<std::chrono::high_resolution_clock> mTLastFrame = std::chrono::high_resolution_clock::now();
		std::chrono::duration<double> mDeltaTime{};
		std::chrono::time_point<std::chrono::high_resolution_clock> mTLastCounted = std::chrono::high_resolution_clock::now();
		size_t mFrame = 0;
		size_t mActualFPS = 0;

		std::shared_ptr<ro::RenderTarget> mDisplayTarget;
		std::optional<ro::RenderGraph> mGraph{};
		std::optional<ro::RenderResources> mResources{};
		ro::RenderTargetPool mTargetPool{};
	};
}
