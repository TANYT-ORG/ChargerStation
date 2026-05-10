/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "View.hxx"

#include "Camera.hxx"
#include "FrameBuffer.hxx"
#include "RenderTarget.hxx"

#include <glm/gtc/type_ptr.hpp>

using namespace sui;
using namespace sui::ro;

void View::clear(const uint16_t flags, const uint32_t rgba, const float depth, const uint8_t stencil) const {
	bgfx::setViewClear(mId, flags, rgba, depth, stencil);
}

void View::setRect(const glm::vec2 pos, const glm::vec2 size) const {
	return setRect(
		static_cast<uint16_t>(pos.x),
		static_cast<uint16_t>(pos.y),
		static_cast<uint16_t>(size.x),
		static_cast<uint16_t>(size.y)
	);
}

void View::setRect(const uint16_t x, const uint16_t y, const uint16_t width, const uint16_t height) const {
	bgfx::setViewRect(mId, x, y, width, height);
}

void View::setTransform(const Camera& camera) const {
	bgfx::setViewTransform(mId, glm::value_ptr(camera.getView()), glm::value_ptr(camera.getProjection()));
}

void View::setFrameBuffer(const FrameBuffer& frameBuffer) const {
	bgfx::setViewFrameBuffer(mId, frameBuffer.handle());
}

void View::setRenderTarget(const std::shared_ptr<RenderTarget>& target) const {
	setFrameBuffer(target->getFrameBuffer());
	const auto targetSize = target->getActualResolution();
	setRect({}, targetSize);
	setTransform(Camera{ targetSize });
}

void View::setRenderTarget(const std::weak_ptr<RenderTarget>& target) const {
	if (const auto spTarget = target.lock()) {
		setRenderTarget(spTarget);
	}
}

void View::setMode(Mode mode) const {
	const auto v = [mode] -> bgfx::ViewMode::Enum {
		switch (mode) {
		case Mode::SEQUENTIAL:
			return bgfx::ViewMode::Sequential;
		case Mode::DYNAMIC:
		default:
			return bgfx::ViewMode::Default;
		}
	}();
	bgfx::setViewMode(mId, v);
}


void View::bind() const {
	bgfx::touch(mId);
}

void View::submit(const bgfx::ProgramHandle shader) const {
	bgfx::submit(mId, shader);
}

void View::setName(const std::string_view name) REL_CONST {
	bgfx::setViewName(mId, name.data());
#ifdef DEBUG
	mName = name;
#endif
}


View View::next() const {
	return View{ static_cast<unsigned short>(mId + 1) };
}