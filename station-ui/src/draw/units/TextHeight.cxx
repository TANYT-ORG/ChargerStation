/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "TextHeight.hxx"

#include "Drawing.hxx"
#include "TextSize.hxx"

using namespace sui;
using namespace sdu;

float TextHeight::calc(const Drawing& drawing, const std::string_view text, const float size) {
	return drawing.calc<TextSize>(text, size).y;
}
