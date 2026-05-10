#include "Drawing.hxx"

#include <draw/units/Blit.hxx>
#include <draw/units/ShapeVertex.hxx>
#include <draw/units/Text.hxx>
#include <render/Renderer.hxx>

using namespace sui;
using namespace sui::ro;
using namespace sdu;

glm::vec2 Drawing::getResolution() const {
	return mRenderer.getResolution();
}
glm::vec4 Drawing::getSafeArea() const {
	const auto invScale = 1.0f / getRenderScale();
	const auto rendererScale = mRenderer.getRenderScale();
	auto safeArea = mRenderer.getSafeArea();
	safeArea.x *= invScale.x * rendererScale.x;
	safeArea.y *= invScale.y * rendererScale.y;
	safeArea.z *= invScale.x * rendererScale.x;
	safeArea.w *= invScale.y * rendererScale.y;
	return safeArea;
}
Region Drawing::getSafeRegion() const {
	return getSafeArea();
}
glm::vec2 Drawing::getRenderScale() const {
	return glm::max(mRenderer.getRenderScale(), mRenderer.getDisplayScale());
}
std::chrono::duration<double> Drawing::getDeltaTime() const {
	return mRenderer.getDeltaTime();
}
size_t Drawing::getFPS() const {
	return mRenderer.getFPS();
}

void Drawing::pushTransform(const Transform& transform, const bool identity) {
	if (mTransformStack.empty() or identity) {
		mTransformStack.emplace_back(transform);
	} else {
		mTransformStack.emplace_back(mTransformStack.back().transform(transform));
	}
}

void Drawing::popTransform() {
	ASSERT(not mTransformStack.empty());
	mTransformStack.pop_back();
}

void Drawing::draw(const Drawing& other, const std::optional<Drawing>& mask) {
	draw(other, Colors::WHITE, mask);
}

void Drawing::draw(const Drawing& other, Color color, const std::optional<Drawing>& mask) {
	// Flush shape vertices
	ShapeVertex::flush(*this);
	Text::flush(*this);

	draw<Blit>(Sampler{ other }, color, mask.has_value() ? Sampler{ mask.value() } : Sampler{});
	if (not mask.has_value()) {
		ASSERT(not mPass->mItems.empty(), "Blitting a drawing should emit a render item");
		mPass->mItems.back().mFlattenIfSingleUse = true;
	}
}

void Drawing::draw(Drawing& drawing, const Drawing& draw, const std::optional<Drawing>& mask) {
	drawing.draw(draw, mask);
}

void Drawing::draw(Drawing& drawing, const Drawing& draw, const Color color, const std::optional<Drawing>& mask) {
	drawing.draw(draw, color, mask);
}

void Drawing::submit(std::shared_ptr<ro::RenderTarget> target) const {
	ShapeVertex::flush(const_cast<Drawing&>(*this));
	Text::flush(const_cast<Drawing&>(*this));

	if (not target) {
		if (Type::MASK == mType) {
			target = std::make_shared<ro::RenderTarget>(mRenderer, ro::RenderTarget::Type::MASK, 1);
		} else if (Type::COLOR == mType) {
			target = std::make_shared<ro::RenderTarget>(mRenderer, ro::RenderTarget::Type::COLOR, 1);
		}
	}
	ASSERT(target != nullptr, "You need to submit the drawing to a RenderTarget");

	mPass->setTarget(target);
	mRenderer.graph().submit(mPass);
}
