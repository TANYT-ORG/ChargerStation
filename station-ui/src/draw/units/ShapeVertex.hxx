#pragma once

#include "Drawing.hxx"

namespace sdu {
	struct ShapeVertex {
		// Add one vertex to the draw queue
		static void draw(Drawing& drawing, ro::PosColorVertex vertex);
		static void draw(Drawing& drawing, glm::vec2 position, Color color = Colors::WHITE);
		// Flush all of the vertices as one RenderItem of the drawing
		static void flush(Drawing& drawing);
	};
}
