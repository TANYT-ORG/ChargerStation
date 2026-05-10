/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "TextWrapRegion.hxx"
#include "Drawing.hxx"
#include "TextWrapLines.hxx"

using namespace sdu;

glm::vec2 TextWrapRegion::calc(const Drawing& drawing, float maxWidth, std::string_view text, float fontSize) {
	if (maxWidth <= 0.0f) {
		return drawing.calc<TextSize>(text, fontSize);
	}
	return detail::calcWrappedSize(drawing, text, fontSize, maxWidth);
}
