/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>

namespace sui {
	struct RootContainerImpl {
		void calcLayout(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			// Set the control size to fill the screen
			const auto safeRegion = drawing.getSafeRegion();
			layout.setRegion(safeRegion);
			layout.setMaxRegion(safeRegion);

			// Update child positions
			wrapper.forEach([&](auto& cell) {
				cell.control().layout() = layout;
			});

			wrapper.calcChildLayouts(drawing, state);
		}

		void draw(sdu::Drawing& drawing, auto& state, auto& layout, auto& wrapper) {
			const auto scale = drawing.getRenderScale();
			ro::Transform scaleTransform;
			scaleTransform.scale(glm::vec3{scale, 1.0f});

			drawing.pushTransform(scaleTransform);
			// Render children scaled
			wrapper.forEach([&](auto& cell) {
				cell.control().draw(drawing, state);
			});
			drawing.popTransform();
		}
	};
	static constexpr RootContainerImpl RootContainer;
}