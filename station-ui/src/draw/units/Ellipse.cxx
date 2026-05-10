/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Ellipse.hxx"

#include "ShapeVertex.hxx"

#include <algorithm>
#include <cmath>

using namespace sui;
using namespace sdu;

namespace {
	[[nodiscard]] size_t ellipseSegments(const glm::vec2 radii) {
		return std::max<size_t>(16, static_cast<size_t>(std::ceil(std::max(radii.x, radii.y) * 0.35f)));
	}
}

void Ellipse::draw(Drawing& drawing, const glm::vec2 min, const glm::vec2 max, const Color color) {
	const glm::vec2 size = max - min;
	if (size.x <= 0.0f || size.y <= 0.0f) {
		return;
	}

	const glm::vec2 center = (min + max) * 0.5f;
	const glm::vec2 radii = size * 0.5f;
	const auto segments = ellipseSegments(radii);

	auto topBottomAt = [&](const float t) {
		const float x = min.x + (max.x - min.x) * t;
		const float normalizedX = (x - center.x) / radii.x;
		const float yFactor = std::sqrt(std::max(0.0f, 1.0f - normalizedX * normalizedX));
		const float yOffset = radii.y * yFactor;

		return std::pair{
			glm::vec2{ x, center.y - yOffset },
			glm::vec2{ x, center.y + yOffset }
		};
	};

	const auto [firstTop, _] = topBottomAt(0.0f);
	drawing.draw<ShapeVertex>(firstTop, Colors::TRANSPARENT);
	drawing.draw<ShapeVertex>(firstTop, Colors::TRANSPARENT);

	for (size_t i = 0; i <= segments; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(segments);
		const auto [top, bottom] = topBottomAt(t);
		drawing.draw<ShapeVertex>(top, color);
		drawing.draw<ShapeVertex>(bottom, color);
	}

	const auto [_, lastBottom] = topBottomAt(1.0f);
	drawing.draw<ShapeVertex>(lastBottom, Colors::TRANSPARENT);
}
