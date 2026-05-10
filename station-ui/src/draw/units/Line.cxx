/*
* (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Line.hxx"

#include "Drawing.hxx"
#include "Rect.hxx"

#include <render/Transform.hxx>
#include <render/Vertex.hxx>

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/compatibility.hpp>

using namespace sui;
using namespace sdu;

void Line::draw(Drawing& drawing, glm::vec2 start, glm::vec2 end, const Color color, const float thickness) {
	start.y -= thickness * 0.5f;
	end.y -= thickness * 0.5f;

	const auto dir = end - start;
	const auto len = glm::length(dir);
	const auto angle = glm::atan2(dir.y, dir.x);

	Transform transform;
	transform.translate(glm::vec3{ start, 0.0f });
	transform.rotate(glm::vec3{0.0f, 0.0f, 1.0f}, angle);
	transform.scale(glm::vec3{ len, thickness, 1.0f });

	drawing.pushTransform(transform);
	drawing.draw<Rect>(glm::vec2{}, glm::vec2{1.0f}, color);
	drawing.popTransform();
}
