#pragma once

#include "PassHandle.hxx"

#include <bgfx/bgfx.h>

#include <variant>

namespace sui::ro {
	struct RenderGraph;

	struct Sampler {
		static constexpr uint32_t gDefaultFlags = UINT32_MAX;
		static constexpr uint32_t gExactCopyFlags =
			BGFX_SAMPLER_MIN_POINT |
			BGFX_SAMPLER_MAG_POINT |
			BGFX_SAMPLER_MIP_POINT |
			BGFX_SAMPLER_U_CLAMP |
			BGFX_SAMPLER_V_CLAMP;

		using sampler_src_t = std::variant<
			std::monostate,
			bgfx::TextureHandle,
			PassHandle
		>;
		sampler_src_t mSource{};
		uint32_t mFlags = gDefaultFlags;

		constexpr Sampler() = default;
		// ReSharper disable once CppNonExplicitConvertingConstructor
		constexpr Sampler(bgfx::TextureHandle texture, uint32_t flags = gDefaultFlags) : mSource{ texture }, mFlags(flags) {}; // NOLINT(*-explicit-constructor)
		// ReSharper disable once CppNonExplicitConvertingConstructor
		constexpr Sampler(PassHandle pass, uint32_t flags = gExactCopyFlags) : mSource{ pass }, mFlags(flags) {}; // NOLINT(*-explicit-constructor)

		[[nodiscard]] bgfx::TextureHandle resolve(const RenderGraph& graph) const;
		// If this sampler has anything to sample
		[[nodiscard]] bool valid() const;
		[[nodiscard]] uint32_t flags() const { return mFlags; }
	};
}
