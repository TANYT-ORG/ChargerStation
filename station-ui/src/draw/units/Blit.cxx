/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Blit.hxx"

#include "Drawing.hxx"
#include "Image.hxx"

using namespace sui;
using namespace sdu;

void Blit::draw(Drawing& drawing, const Sampler& sampler, const Color color, const Sampler& mask) {
	drawing.pushTransform({}, true);
	const auto resolution = drawing.getResolution();
	drawing.draw<Image>(glm::vec2{}, resolution, sampler, color, mask);
	//const auto safeArea = drawing.getSafeArea();
	//drawing.draw<Image>(glm::vec2{ safeArea }, glm::vec2{ safeArea.z, safeArea.w }, sampler, color);
	drawing.popTransform();
}
