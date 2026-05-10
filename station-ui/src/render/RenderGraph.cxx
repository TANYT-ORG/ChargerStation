#include "RenderGraph.hxx"

#include "Renderer.hxx"
#include "PassHandle.hxx"

#include <algorithm>
#include <optional>
#include <variant>

using namespace sui;
using namespace sui::ro;

namespace {
	const PassHandle* asPassHandle(const Sampler& sampler) {
		return std::get_if<PassHandle>(&sampler.mSource);
	}

	const bgfx::TextureHandle* asTextureHandle(const Sampler& sampler) {
		return std::get_if<bgfx::TextureHandle>(&sampler.mSource);
	}

	bool isDefaultMaskSampler(const Sampler& sampler, const bgfx::TextureHandle defaultMask) {
		if (not sampler.valid()) {
			return true;
		}

		if (const auto* pass = asPassHandle(sampler)) {
			return false;
		}

		if (const auto* texture = asTextureHandle(sampler)) {
			return bgfx::isValid(*texture) and texture->idx == defaultMask.idx;
		}

		return false;
	}

	struct FlattenCandidate {
		PassHandle mSource{};
		PassHandle mTarget{};
		size_t mItemIndex = 0;
		glm::vec4 mColor = Colors::WHITE;
	};

	bool flattenSingleUseNestedDrawing(RenderGraph& graph) {
		struct Usage {
			size_t mCount = 0;
			std::optional<FlattenCandidate> mCandidate{};
		};

		std::vector<Usage> usages(graph.mRenderPasses.size());
		const auto defaultMask = graph.mRenderer.resources().get<"default_mask">().handle();

		for (const auto targetHandle : graph.mDrawOrder) {
			const auto& pass = graph.mRenderPasses.at(targetHandle);
			for (size_t itemIndex = 0; itemIndex < pass.mItems.size(); ++itemIndex) {
				const auto& item = pass.mItems.at(itemIndex);
				if (const auto* colorPass = asPassHandle(item.mColorSampler)) {
					auto& usage = usages.at(colorPass->mValue);
					++usage.mCount;
					if (
						usage.mCount == 1 and
						item.mFlattenIfSingleUse and
						isDefaultMaskSampler(item.mMaskSampler, defaultMask) and
						colorPass->mValue != targetHandle.mValue
					) {
						usage.mCandidate = FlattenCandidate{
							.mSource = *colorPass,
							.mTarget = targetHandle,
							.mItemIndex = itemIndex,
							.mColor = item.mColor
						};
					} else {
						usage.mCandidate.reset();
					}
				}

				if (const auto* maskPass = asPassHandle(item.mMaskSampler)) {
					auto& usage = usages.at(maskPass->mValue);
					++usage.mCount;
					usage.mCandidate.reset();
				}
			}
		}

		for (const auto& usage : usages) {
			if (usage.mCount != 1 or not usage.mCandidate.has_value()) {
				continue;
			}

			const auto candidate = usage.mCandidate.value();
			auto& targetPass = graph.mRenderPasses.at(candidate.mTarget);
			auto& sourcePass = graph.mRenderPasses.at(candidate.mSource);

			std::vector<RenderItem> flattenedItems = sourcePass.mItems;
			for (auto& item : flattenedItems) {
				item.mColor *= candidate.mColor;
			}

			auto insertIt = targetPass.mItems.begin() + static_cast<std::ptrdiff_t>(candidate.mItemIndex);
			insertIt = targetPass.mItems.erase(insertIt);
			targetPass.mItems.insert(insertIt, flattenedItems.begin(), flattenedItems.end());

			std::erase_if(graph.mDrawOrder, [&](const auto handle) {
				return handle.mValue == candidate.mSource.mValue;
			});

			sourcePass.mItems.clear();
			sourcePass.mTarget.reset();
			sourcePass.mRendered = false;
			return true;
		}

		return false;
	}
}

PassRef RenderGraph::pass() {
	// Each pass starts with a camera sized to the renderer's current output.
	auto& pass = mRenderPasses.emplace_back(Camera{ mRenderer.getResolution() });
	const auto handleId = static_cast<uint16_t>(mRenderPasses.size() - 1);
#ifdef DEBUG
	pass.mHandle.mValue = handleId;
#endif
	return { this, handleId };
}

void RenderGraph::submit(PassHandle pass) {
#ifdef DEBUG
	for (auto& [ handle ] : mDrawOrder) {
		ASSERT( handle  != pass.mValue, "Pass already submitted to graph!");
	}
#endif

	mDrawOrder.emplace_back(pass);
}

void RenderGraph::render() {
	mRenderer.beginFrame();
	while (flattenSingleUseNestedDrawing(*this)) {}

	// View 0 clears the backbuffer once. Later views are layered in submission order.
	View view{0};
	view.setRenderTarget(mRenderer.getDisplayTarget());
	view.clear(BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, Colors::TRANSPARENT, 1.0f, 0);
	view.setMode(View::Mode::SEQUENTIAL);
	view.bind();
	for (const auto handle : mDrawOrder) {
		view = view.next();
		view.setMode(View::Mode::SEQUENTIAL); // Use sequential bc we're drawing a UI & expect things to draw in order
		view.bind();

		auto& pass = mRenderPasses.at(handle);
		if (pass.mTarget) {
			view.setName(std::format("Pass: {} | {}", handle.mValue, pass.mTarget->type() == RenderTarget::Type::MASK ? "MASK" : "COLOR/OUTPUT"));
		} else {
			view.setName(std::format("Pass: {}", handle.mValue));
		}
		if (not pass.mRendered) {
			pass.render(mRenderer, view);
		}
	}

	mRenderer.endFrame();
}

void RenderGraph::reset() {
	// reset() keeps vector capacity but forgets the previous frame's passes/order.
	mRenderPasses.resize(0);
	mDrawOrder.resize(0);
}
