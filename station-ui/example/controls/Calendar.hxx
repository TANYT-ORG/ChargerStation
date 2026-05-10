#pragma once

#include <draw/units/Drawing.hxx>
#include <spatial/Layout.hxx>

// Placeholder custom control for experimenting with bespoke draw() implementations.
struct CalendarImpl {
	void draw(sdu::Drawing& drawing, auto& state, sui::Layout& layout, auto& wrapper) {

	}
};
static constexpr CalendarImpl Calendar;
