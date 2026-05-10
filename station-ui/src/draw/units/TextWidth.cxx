/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "TextWidth.hxx"

#include "TextSize.hxx"

#include <draw/units/Drawing.hxx>

using namespace sui;
using namespace sdu;

float TextWidth::calc(const Drawing& drawing, const std::string_view text, const float size) {
	return drawing.calc<TextSize>(text, size).x;
}
