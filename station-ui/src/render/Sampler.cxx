#include "Sampler.hxx"

#include "RenderGraph.hxx"
#include "RenderPass.hxx"
#include "RenderTarget.hxx"

using namespace sui;
using namespace sui::ro;

bgfx::TextureHandle Sampler::resolve(const RenderGraph& graph) const {
	return std::visit([&]<typename T>(T&& src) -> bgfx::TextureHandle {
		using src_t = std::remove_const_t<std::remove_reference_t<T>>;
		if constexpr (std::is_same_v<src_t, bgfx::TextureHandle>) {
			return src;
		} else if constexpr (std::is_same_v<src_t, PassHandle>) {
			auto& pass = graph.mRenderPasses.at(src);
			// Each pass can produce a render output, and here we need that resource
			ASSERT(pass.mRendered, "A pass was referenced by a sampler, but it has not been rendered yet.");
			ASSERT(pass.mTarget != nullptr, "A pass output is needed, but the pass has no render target");

			auto& target = pass.mTarget;
			if (const auto* tex = target->getRenderTexture()) {
				return tex->handle();
			}
			return { bgfx::kInvalidHandle };
		} else {
			return { bgfx::kInvalidHandle };
		}
	}, mSource);
}

bool Sampler::valid() const {
	return std::visit([&]<typename T>(T&& src) -> bool {
		using src_t = std::remove_const_t<std::remove_reference_t<T>>;
		if constexpr (std::is_same_v<src_t, bgfx::TextureHandle>) {
			return bgfx::isValid(src);
		} else if constexpr (std::is_same_v<src_t, PassHandle>) {
			return true;
		} else {
			return false;
		}
	}, mSource);
}
