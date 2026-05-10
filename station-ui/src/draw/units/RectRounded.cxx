/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "RectRounded.hxx"

#include "Rect.hxx"
#include "ShapeVertex.hxx"

#include <algorithm>
#include <cmath>

using namespace sui;
using namespace sdu;

namespace {
	[[nodiscard]] size_t roundedRectSegments(const glm::vec2 size, const float radius) {
		if (radius <= 0.0f) {
			return 1;
		}
		return std::max<size_t>(16, static_cast<size_t>(std::ceil(std::max({ size.x, size.y, radius }) * 0.35f)));
	}
}

void RectRounded::draw(Drawing& drawing, const glm::vec2 min, const glm::vec2 max, const float radius, const Color color) {
	const glm::vec2 size = max - min;
	if (size.x <= 0.0f || size.y <= 0.0f) {
		return;
	}

	const float clampedRadius = std::clamp(radius, 0.0f, std::min(size.x, size.y) * 0.5f);
	if (clampedRadius <= 0.0f) {
		drawing.draw<Rect>(min, max, color);
		return;
	}

	const float leftCenter = min.x + clampedRadius;
	const float rightCenter = max.x - clampedRadius;
	const auto segments = roundedRectSegments(size, clampedRadius);

	auto topBottomAt = [&](const float x) {
		float inset = 0.0f;

		if (x < leftCenter) {
			const float dx = x - leftCenter;
			inset = clampedRadius - std::sqrt(std::max(0.0f, clampedRadius * clampedRadius - dx * dx));
		} else if (x > rightCenter) {
			const float dx = x - rightCenter;
			inset = clampedRadius - std::sqrt(std::max(0.0f, clampedRadius * clampedRadius - dx * dx));
		}

		return std::pair{
			glm::vec2{ x, min.y + inset },
			glm::vec2{ x, max.y - inset }
		};
	};

	const auto [firstTop, _] = topBottomAt(min.x);
	drawing.draw<ShapeVertex>(firstTop, Colors::TRANSPARENT);
	drawing.draw<ShapeVertex>(firstTop, Colors::TRANSPARENT);

	for (size_t i = 0; i <= segments; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(segments);
		const float x = min.x + (max.x - min.x) * t;
		const auto [top, bottom] = topBottomAt(x);
		drawing.draw<ShapeVertex>(top, color);
		drawing.draw<ShapeVertex>(bottom, color);
	}

	const auto [_, lastBottom] = topBottomAt(max.x);
	drawing.draw<ShapeVertex>(lastBottom, Colors::TRANSPARENT);
}
