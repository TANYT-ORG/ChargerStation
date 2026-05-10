#pragma once

#include "Common.hxx"

#include <draw/units/Line.hxx>
#include <ui/common/FormatLabel.hxx>
#include <ui/common/Spacer.hxx>
#include <ui/common/Spinner.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/container/MarginContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/Control.hxx>

#include <algorithm>
#include <array>
#include <cmath>

struct AnalyticsGraphImpl {
	static constexpr std::array<std::string_view, 12> Months{
		"Jan", "Feb", "Mar", "Apr", "May", "Jun",
		"Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
	};
	static constexpr std::array<std::string_view, 12> Weeks{
		"W1", "W2", "W3", "W4", "W5", "W6",
		"W7", "W8", "W9", "W10", "W11", "W12"
	};
	static constexpr std::array<std::string_view, 14> Days{
		"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun",
		"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"
	};
	static constexpr std::array<std::string_view, 24> Hours{
		"12a", "1a", "2a", "3a", "4a", "5a", "6a", "7a",
		"8a", "9a", "10a", "11a", "12p", "1p", "2p", "3p",
		"4p", "5p", "6p", "7p", "8p", "9p", "10p", "11p"
	};

	static void request(sui::Websocket* ws, int unit) {
		if (ws == nullptr) {
			return;
		}

		glz::generic payload;
		payload["unit"] = static_cast<double>(unit);
		ws->template send_action<"analytics.request">(payload);
	}

	static std::vector<float> floatsFromJson(const glz::generic& values) {
		std::vector<float> result;
		if (!values.is_array()) {
			return result;
		}

		const auto& array = values.get_array();
		result.reserve(array.size());
		for (const auto& value : array) {
			result.push_back(static_cast<float>(value.get<double>()));
		}
		return result;
	}

	static void assignSeries(std::vector<float>& target, const glz::generic& data, std::string_view key) {
		if (!data.contains(key)) {
			return;
		}

		auto values = floatsFromJson(data[key]);
		if (!values.empty()) {
			target = std::move(values);
		}
	}

	static std::string_view labelFor(int unit, std::size_t index) {
		switch (unit) {
		case 0:
			return Months.at(index % Months.size());
		case 1:
			return Weeks.at(index % Weeks.size());
		case 2:
			return Days.at(index % Days.size());
		case 3:
			return Hours.at(index % Hours.size());
		default:
			return "";
		}
	}

	void on(WSConnectedEvent* event, auto& state, auto& lyt, auto& wrapper) {
		request(event->mWS, state.mSelectedUnit);
	}

	void on(WSActionEvent* event, auto& state, auto& lyt, auto& wrapper) {
		if (event->mAction == "analytics.refresh") {
			const auto& data = event->mData;
			if (!data.contains("unit") || static_cast<int>(data["unit"].get<double>()) != state.mSelectedUnit) {
				return;
			}

			assignSeries(state.mTotalDemographicsData, data, "total");
			assignSeries(state.mMaleData, data, "male");
			assignSeries(state.mFemaleData, data, "female");
			assignSeries(state.mOtherData, data, "other");
			assignSeries(state.mAge18Data, data, "age18");
			assignSeries(state.mAge25Data, data, "age25");
			assignSeries(state.mAge35Data, data, "age35");
			assignSeries(state.mAge45Data, data, "age45");
			assignSeries(state.mStudentsData, data, "students");
			assignSeries(state.mNonStudentsData, data, "non_students");
		}
	}

	void draw(Drawing& d, auto& state, auto& lyt, auto& wrapper) {
		Drawing graph = d.derive();
		graph.draw<RectRounded>(lyt.min(), lyt.max(), 8.0f, CardColor.lerp(Colors::WHITE, 0.08f));

		const glm::vec2 cardMin = lyt.min() + glm::vec2{ 18.0f, 14.0f };
		const glm::vec2 cardMax = lyt.max() - glm::vec2{ 18.0f, 16.0f };

		graph.draw<Text>(cardMin, std::format("{} Listener Analytics", gDashState.mGraphUnit), 20.0f, Colors::WHITE);
		graph.draw<Text>(
			cardMin + glm::vec2{ 0.0f, 24.0f },
			"Checkboxes control which lines are visible.",
			13.0f,
			Colors::GRAY
		);

		const glm::vec2 plotMin = cardMin + glm::vec2{ 46.0f, 70.0f };
		const glm::vec2 plotMax = cardMax - glm::vec2{ 12.0f, 66.0f };
		const glm::vec2 plotSize = plotMax - plotMin;

		if (plotSize.x <= 20.0f || plotSize.y <= 20.0f) {
			d.draw<Drawing>(graph);
			return;
		}

		std::size_t pointCount = 0;
		auto measureSeries = [&](const std::vector<float>& values) {
			pointCount = std::max(pointCount, values.size());
		};

		measureSeries(state.mTotalDemographicsData);
		measureSeries(state.mMaleData);
		measureSeries(state.mFemaleData);
		measureSeries(state.mOtherData);
		measureSeries(state.mAge18Data);
		measureSeries(state.mAge25Data);
		measureSeries(state.mAge35Data);
		measureSeries(state.mAge45Data);
		measureSeries(state.mStudentsData);
		measureSeries(state.mNonStudentsData);

		if (pointCount == 0) {
			graph.draw<Text>(
				plotMin + glm::vec2{ 20.0f, plotSize.y * 0.45f },
				"No analytics data available.",
				16.0f,
				Colors::GRAY
			);

			d.draw<Drawing>(graph);
			return;
		}

		float maxValue = 0.0f;
		int enabledCount = 0;

		auto scanSeries = [&](bool enabled, const std::vector<float>& values) {
			if (!enabled) {
				return;
			}

			if (values.empty()) {
				return;
			}

			++enabledCount;

			for (std::size_t i = 0; i < values.size(); ++i) {
				maxValue = std::max(maxValue, values.at(i));
			}
		};

		scanSeries(state.mTotalDemographics, state.mTotalDemographicsData);
		scanSeries(state.mMale, state.mMaleData);
		scanSeries(state.mFemale, state.mFemaleData);
		scanSeries(state.mOther, state.mOtherData);
		scanSeries(state.mAge18, state.mAge18Data);
		scanSeries(state.mAge25, state.mAge25Data);
		scanSeries(state.mAge35, state.mAge35Data);
		scanSeries(state.mAge45, state.mAge45Data);
		scanSeries(state.mStudents, state.mStudentsData);
		scanSeries(state.mNonStudents, state.mNonStudentsData);

		if (enabledCount == 0) {
			graph.draw<Text>(
				plotMin + glm::vec2{ 20.0f, plotSize.y * 0.45f },
				"Select one or more demographics to show the graph.",
				16.0f,
				Colors::GRAY
			);

			d.draw<Drawing>(graph);
			return;
		}

		const float chartMax = std::max(10.0f, std::ceil(maxValue / 10.0f) * 10.0f);

		for (int i = 0; i <= 4; ++i) {
			const float t = static_cast<float>(i) / 4.0f;
			const float y = plotMax.y - (plotSize.y * t);
			const int label = static_cast<int>(chartMax * t);

			graph.draw<Line>(
				glm::vec2{ plotMin.x, y },
				glm::vec2{ plotMax.x, y },
				Colors::WHITE.lerp(Colors::TRANSPARENT, 0.82f)
			);

			graph.draw<Text>(
				glm::vec2{ cardMin.x, y - 8.0f },
				std::to_string(label),
				12.0f,
				Colors::GRAY
			);
		}

		graph.draw<Line>(
			plotMin,
			glm::vec2{ plotMin.x, plotMax.y },
			Colors::WHITE.lerp(Colors::TRANSPARENT, 0.35f)
		);

		graph.draw<Line>(
			glm::vec2{ plotMin.x, plotMax.y },
			plotMax,
			Colors::WHITE.lerp(Colors::TRANSPARENT, 0.35f)
		);

		const std::size_t labelStep = std::max<std::size_t>(1, pointCount / 6);
		const float pointDenom = static_cast<float>(std::max<std::size_t>(1, pointCount - 1));

		for (std::size_t i = 0; i < pointCount; i += labelStep) {
			const float x = plotMin.x + (plotSize.x * static_cast<float>(i) / pointDenom);

			graph.draw<Text>(
				glm::vec2{ x - 10.0f, plotMax.y + 10.0f },
				labelFor(state.mSelectedUnit, i),
				12.0f,
				Colors::GRAY
			);
		}

		auto pointFor = [&](std::size_t index, float value, std::size_t count) {
			const float denom = static_cast<float>(std::max<std::size_t>(1, count - 1));

			const float x = plotMin.x + (plotSize.x * static_cast<float>(index) / denom);
			const float y = plotMax.y - (plotSize.y * (value / chartMax));

			return glm::vec2{ x, y };
		};

		const float legendStartX = cardMin.x + 6.0f;
		const float legendRight = cardMax.x - 6.0f;
		const float legendStartY = plotMax.y + 36.0f;
		const float legendRowHeight = 18.0f;
		const float legendBoxSize = 12.0f;
		const float legendTextOffset = 18.0f;
		const float legendItemGap = 18.0f;
		const float legendFontSize = 13.0f;

		float legendX = legendStartX;
		float legendY = legendStartY;
		bool legendRowEmpty = true;

		auto estimateTextWidth = [](std::string_view text, float fontSize) {
			return static_cast<float>(text.size()) * fontSize * 0.55f;
		};

		auto drawLegendItem = [&](std::string_view name, auto color) {
			const float textWidth = estimateTextWidth(name, legendFontSize);
			const float itemWidth = legendTextOffset + textWidth + legendItemGap;

			if (!legendRowEmpty && legendX + itemWidth > legendRight) {
				legendX = legendStartX;
				legendY += legendRowHeight;
				legendRowEmpty = true;
			}

			graph.draw<Rect>(
				glm::vec2{ legendX, legendY + 4.0f },
				glm::vec2{ legendX + legendBoxSize, legendY + 4.0f + legendBoxSize },
				color
			);

			graph.draw<Text>(
				glm::vec2{ legendX + legendTextOffset, legendY },
				name,
				legendFontSize,
				Colors::WHITE
			);

			legendX += itemWidth;
			legendRowEmpty = false;
		};

		auto drawSeries = [&](std::string_view name, bool enabled, const std::vector<float>& values, auto color) {
			if (!enabled) {
				return;
			}

			if (values.empty()) {
				return;
			}

			glm::vec2 last = pointFor(0, values.at(0), values.size());
			graph.draw<Rect>(last - glm::vec2{ 3.0f }, last + glm::vec2{ 3.0f }, color);

			for (std::size_t i = 1; i < values.size(); ++i) {
				const glm::vec2 next = pointFor(i, values.at(i), values.size());

				graph.draw<Line>(last, next, color);
				graph.draw<Rect>(next - glm::vec2{ 3.0f }, next + glm::vec2{ 3.0f }, color);

				last = next;
			}

			drawLegendItem(name, color);
		};

		drawSeries("Total Listeners", state.mTotalDemographics, state.mTotalDemographicsData, Colors::WHITE);
		drawSeries("Male", state.mMale, state.mMaleData, Colors::LIGHT_BLUE);
		drawSeries("Female", state.mFemale, state.mFemaleData, Colors::RED.lerp(Colors::WHITE, 0.45f));
		drawSeries("Rather Not Say", state.mOther, state.mOtherData, Colors::ORANGE);
		drawSeries("18-24", state.mAge18, state.mAge18Data, Colors::GREEN);
		drawSeries("25-34", state.mAge25, state.mAge25Data, Colors::LIGHT_BLUE.lerp(Colors::WHITE, 0.45f));
		drawSeries("35-44", state.mAge35, state.mAge35Data, Colors::RED);
		drawSeries("45+", state.mAge45, state.mAge45Data, Colors::GRAY);
		drawSeries("Students", state.mStudents, state.mStudentsData, Colors::WHITE.lerp(Colors::GREEN, 0.45f));
		drawSeries("Non-Students", state.mNonStudents, state.mNonStudentsData, Colors::WHITE.lerp(Colors::ORANGE, 0.45f));

		d.draw<Drawing>(graph);
	}
};
static constexpr AnalyticsGraphImpl AnalyticsGraph;

// HomeTab is a mostly static composition example: labels, checkboxes, and cards laid out
// with nested containers. It is a good first dashboard tab to read because there is very
// little behavior hidden behind event handlers.
static constexpr auto HomeTab = Control.of(MarginContainer.margin<glm::vec4{10.0f}>()).with<[] {
	return Control.of(VContainer).with<Shrink, [] {
		return Control.of(CenterContainer).with<[] {
			return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
				return Control.of(Segmented.uses<&DashboardState::mSelectedUnit>().that<Binds::fn<[](SegmentedChanged* event, auto& state, auto& lyt, auto& wrapper) {
					switch (state.mSelectedUnit) {
					case 0:
						state.mGraphUnit = "Monthly";
						break;
					case 1:
						state.mGraphUnit = "Weekly";
						break;
					case 2:
						state.mGraphUnit = "Daily";
						break;
					case 3:
						state.mGraphUnit = "Hourly";
						break;
					default:
						state.mGraphUnit = "Unknown";
					}

					// TODO: Call the backend to update the graph data
					auto& app = reinterpret_cast<DashboardApp&>(App::inst());
					if (app.mBackendSocket) {
						AnalyticsGraphImpl::request(&app.mBackendSocket.value(), state.mSelectedUnit);
					}
				}>>()).mixin(MarginContainer).with<[] {
					return Control.of(Label.text<"Monthly">());
				}>().with<[] {
					return Control.of(Label.text<"Weekly">());
				}>().with<[] {
					return Control.of(Label.text<"Daily">());
				}>().with<[] {
					return Control.of(Label.text<"Hourly">());
				}>();
			}>();
		}>();
	}>().with<[] {
		return Control.of(HContainer).with<Shrink, [] {
			return Control.of(MarginContainer.margin<glm::vec4{5.0f}>()).with<[] {
				return Control.mixin(MarginContainer).of(VContainer).cells<Shrink>().with<[] {
					return Control.of(FormatLabel.format<"{} Listeners Overview", &DashboardState::mGraphUnit>().align_x<AlignmentX::Left>());
				}>().with<[] {
					return Control.mixin(MarginContainer.margin<glm::vec4{ 0.0f, 5.0f, 5.0f, 5.0f }>()).of(VContainer).cells<Shrink>().with<[] {
						return Control.of(Label.text<"Toggle Demographics">().align_x<AlignmentX::Left>().color<Colors::GRAY>());
					}>().with<[] {
						return CheckLabel<"Total Listeners", &DashboardState::mTotalDemographics>;
					}>();
				}>().with<[] {
					return Control.mixin(MarginContainer.margin<glm::vec4{ 0.0f, 5.0f, 5.0f, 5.0f }>()).of(VContainer).cells<Shrink>().with<[] {
						return Control.of(Label.text<"Gender">().align_x<AlignmentX::Left>().color<Colors::GRAY>());
					}>().with<[] {
						return Control.of(VContainer).with<[] {
							return CheckLabel<"Male", &DashboardState::mMale>;
						}>().with<[] {
							return CheckLabel<"Female", &DashboardState::mFemale>;
						}>().with<[] {
							return CheckLabel<"Rather Not Say", &DashboardState::mOther>;
						}>();
					}>();
				}>().with<[] {
					return Control.mixin(MarginContainer.margin<glm::vec4{ 0.0f, 5.0f, 5.0f, 5.0f }>()).of(VContainer).cells<Shrink>().with<[] {
						return Control.of(Label.text<"Age Groups">().align_x<AlignmentX::Left>().color<Colors::GRAY>());
					}>().with<[] {
						return Control.of(VContainer).with<[] {
							return CheckLabel<"18-24 years", &DashboardState::mAge18>;
						}>().with<[] {
							return CheckLabel<"25-34 years", &DashboardState::mAge25>;
						}>().with<[] {
							return CheckLabel<"35-44 years", &DashboardState::mAge35>;
						}>().with<[] {
							return CheckLabel<"45+ years", &DashboardState::mAge45>;
						}>();
					}>();
				}>().with<[] {
					return Control.mixin(MarginContainer.margin<glm::vec4{ 0.0f, 5.0f, 5.0f, 5.0f }>()).of(VContainer).cells<Shrink>().with<[] {
						return Control.of(Label.text<"Listener Demographic">().align_x<AlignmentX::Left>().color<Colors::GRAY>());
					}>().with<[] {
						return Control.of(VContainer).with<[] {
							return CheckLabel<"University Students", &DashboardState::mStudents>;
						}>().with<[] {
							return CheckLabel<"Non-Students", &DashboardState::mNonStudents>;
						}>();
					}>();
				}>();
			}>();
		}>().with<[] {
			return Control.of(MarginContainer.margin<glm::vec4{5.0f}>()).with<[] {
				return Control.of(AnalyticsGraph);
			}>();
		}>();
	}>();
}>();
