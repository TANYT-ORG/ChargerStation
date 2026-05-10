/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Drawing.hxx"
#include "TextHeight.hxx"
#include "TextSize.hxx"
#include "TextWidth.hxx"

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

namespace sdu {
	namespace detail {
		inline std::vector<std::string> breakLongToken(const Drawing& drawing, std::string_view token, float fontSize, float maxWidth) {
			std::vector<std::string> lines;
			if (token.empty()) {
				return lines;
			}

			std::string current;
			for (const char ch : token) {
				std::string candidate = current;
				candidate.push_back(ch);

				if (current.empty() or drawing.calc<TextWidth>(candidate, fontSize) <= maxWidth) {
					current = std::move(candidate);
					continue;
				}

				lines.emplace_back(std::move(current));
				current = std::string{1, ch};
			}

			if (not current.empty()) {
				lines.emplace_back(std::move(current));
			}

			return lines;
		}

		inline void appendWrappedToken(const Drawing& drawing, std::vector<std::string>& lines, std::string_view token, float fontSize, float maxWidth) {
			if (token.empty()) {
				return;
			}

			if (lines.empty()) {
				lines.emplace_back();
			}

			auto& currentLine = lines.back();
			const bool lineEmpty = currentLine.empty();
			const std::string candidate = lineEmpty ? std::string{token} : std::format("{} {}", currentLine, token);
			if (drawing.calc<TextWidth>(candidate, fontSize) <= maxWidth) {
				currentLine = candidate;
				return;
			}

			if (not lineEmpty) {
				lines.emplace_back();
				appendWrappedToken(drawing, lines, token, fontSize, maxWidth);
				return;
			}

			for (auto& fragment : breakLongToken(drawing, token, fontSize, maxWidth)) {
				if (currentLine.empty()) {
					currentLine = std::move(fragment);
				} else {
					lines.emplace_back(std::move(fragment));
				}
			}
		}

		inline std::vector<std::string> wrapLines(const Drawing& drawing, std::string_view text, float fontSize, float maxWidth) {
			std::vector<std::string> lines;
			if (text.empty()) {
				lines.emplace_back();
				return lines;
			}

			if (maxWidth <= 0.0f) {
				lines.emplace_back(text);
				return lines;
			}

			std::string token;
			for (const char ch : text) {
				if (ch == '\n') {
					appendWrappedToken(drawing, lines, token, fontSize, maxWidth);
					token.clear();
					lines.emplace_back();
					continue;
				}

				if (ch == ' ') {
					appendWrappedToken(drawing, lines, token, fontSize, maxWidth);
					token.clear();
					continue;
				}

				token.push_back(ch);
			}

			appendWrappedToken(drawing, lines, token, fontSize, maxWidth);
			if (lines.empty()) {
				lines.emplace_back();
			}
			return lines;
		}

		inline glm::vec2 calcWrappedSize(const Drawing& drawing, std::string_view text, float fontSize, float maxWidth) {
			const auto lines = wrapLines(drawing, text, fontSize, maxWidth);
			float width = 0.0f;
			float height = 0.0f;
			for (const auto& line : lines) {
				width = std::max(width, drawing.calc<TextWidth>(line, fontSize));
				height += drawing.calc<TextHeight>(line.empty() ? " " : line, fontSize);
			}
			ASSERT(maxWidth >= width);
			return { width, height };
		}
	}
}
