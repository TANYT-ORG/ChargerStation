/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Circle.hxx"

#include "Ellipse.hxx"

using namespace sui;
using namespace sdu;

void Circle::draw(Drawing& drawing, const glm::vec2 center, const float radius, const Color color) {
	drawing.draw<Ellipse>(center-glm::vec2{radius, radius}, center+glm::vec2{radius, radius}, color);
}
