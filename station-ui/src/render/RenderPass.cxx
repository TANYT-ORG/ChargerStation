#include "RenderPass.hxx"

#include "Renderer.hxx"

using namespace sui;
using namespace sui::ro;

void RenderPass::add(const RenderItem& item) {
	mItems.emplace_back(item);
}

void RenderPass::render(Renderer& renderer, REL_CONST View& view) {
#ifdef DEBUG
	if (not mViewName.empty()) {
		view.setName(mViewName);
	}
#endif

	if (mTarget) {
		view.setRenderTarget(mTarget);
	}

	view.setTransform(mCamera);

	const auto resolution = mTarget
		? mTarget->getActualResolution()
		: renderer.getResolution();
	view.setRect(glm::vec2{}, resolution);

	view.bind();

	if (mTarget) {
		if (mTarget->type() == RenderTarget::Type::MASK) {
			view.clear(BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, Colors::WHITE, 1.0f, 0);
			//spdlog::info("Clearing mask view: {}", view.name());
		} else if (mTarget->type() != RenderTarget::Type::DISPLAY) {
			view.clear(BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, Colors::TRANSPARENT, 1.0f, 0);
			//spdlog::info("Clearing color view: {}", view.name());
		}

		//mTarget->debugNowRendered();
	}

	for (auto& item : mItems) {
		item.render(renderer, view);
	}

	mRendered = true;
}

void RenderPass::setTarget(const std::shared_ptr<RenderTarget>& target) {
	// While this looks like a mistake, I assure you this is intentional.
	// This is because the assignment operator (=) returns the value it assigns
	// So by putting () around, I'm trying to say that we're assigning in the expression inside,
	// then, the result of that is used for the if condition. This means we're just checking
	// if mTarget is nullptr. If it isn't, it'll call drawnBy.
	// - Gorney 1/2/2026 (DD/MM/YYYY)
	if ((mTarget = target)) {
#ifdef DEBUG
		mTarget->drawnBy(mHandle);
#endif
	}
}
