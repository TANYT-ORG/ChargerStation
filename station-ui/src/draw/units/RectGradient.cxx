#include "RectGradient.hxx"

#include "ShapeVertex.hxx"

using namespace sui;
using namespace sdu;

void RectGradient::draw(Drawing& drawing, glm::vec2 min, glm::vec2 max, sui::Color color) {
	if (max.x <= min.x || max.y <= min.y) {
		return;
	}

	const glm::vec2 topLeft{ min.x, min.y };
	const glm::vec2 topRight{ max.x, min.y };
	const glm::vec2 bottomLeft{ min.x, max.y };
	const glm::vec2 bottomRight{ max.x, max.y };

	drawing.draw<ShapeVertex>(topLeft, Colors::TRANSPARENT);
	drawing.draw<ShapeVertex>(topLeft, Colors::TRANSPARENT);
	drawing.draw<ShapeVertex>(topLeft, color);
	drawing.draw<ShapeVertex>(topRight, color);
	drawing.draw<ShapeVertex>(bottomLeft, color);
	drawing.draw<ShapeVertex>(bottomRight, color);
	drawing.draw<ShapeVertex>(bottomRight, Colors::TRANSPARENT);
}
