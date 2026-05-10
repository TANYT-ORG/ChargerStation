/*
* (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Image.hxx"

#include "Drawing.hxx"
#include "Mesh.hxx"

#include <render/Renderer.hxx>
#include <render/Transform.hxx>

using namespace sui;
using namespace sdu;

void Image::draw(Drawing& drawing, glm::vec2 min, const glm::vec2 max, const Sampler& sampler, Color color, const Sampler& mask) {
	auto& resources = drawing.mRenderer.resources();

	ASSERT(sampler.valid(), "Invalid sampler");

	Transform transform;
	transform.translate({min, 0.0});
	transform.scale({max-min, 1.0f});
	drawing.pushTransform(transform);

	// Flip the image (blit is upside down for some platforms)
	/*const auto flip = bgfx::getCaps()->originBottomLeft;
	if (flip) {
		Transform invert;
		invert.translate({0.0f, 1.0f, 0.0});
		invert.scale({1.0f, -1.0f, 1.0f});
		drawing.pushTransform(invert);
	}*/

	drawing.draw<Mesh>([&resources]() { resources.get<"blit_m">().bind(); }, resources.get<"blit_s">().handle(), color, sampler, mask);

	/*if (flip)
		drawing.popTransform();*/
	drawing.popTransform();
}
