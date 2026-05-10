/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "TextWrapped.hxx"

#include "Drawing.hxx"
#include "Text.hxx"
#include "TextSize.hxx"
#include "TextWrapLines.hxx"

using namespace sui;
using namespace sdu;

void TextWrapped::draw(Drawing& drawing, std::string_view text, const float fontSize, const glm::vec2& position, float maxWidth, AlignmentX alignX, AlignmentY alignY, Color color) {
	if (maxWidth <= 0.0f) {
		return drawing.draw<Text>(position, text, fontSize, color);
	}

	const auto lines = detail::wrapLines(drawing, text, fontSize, maxWidth);
	float height = 0.0f;
	for (const auto& line : lines) {
		const auto lineSize = drawing.calc<TextSize>(line, fontSize);
		auto linePos = position + glm::vec2{ 0.0f, height };

		if (alignX == AlignmentX::Center) {
			linePos.x += (maxWidth * 0.5f) - (lineSize.x * 0.5f);
		} else if (alignX == AlignmentX::Right) {
			linePos.x += maxWidth - lineSize.x;
		}

		drawing.draw<Text>(linePos, line, fontSize, color);
		height += drawing.calc<TextSize>(line.empty() ? " " : line, fontSize).y;
	}
}
