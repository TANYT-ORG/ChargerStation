#pragma once

#include "Common.hxx"

#include <draw/units/Line.hxx>

#include <date/date.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <shared_mutex>

#include <ui/common/Spacer.hxx>
#include <ui/container/CardContainer.hxx>
#include <ui/container/MinimumContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/pressable/TextButton.hxx>

// A single scheduled item displayed in the calendar grid.
struct TimeBlock {
	using clock = std::chrono::system_clock;
	using duration = clock::duration;
	using time_point = clock::time_point;

	uint64_t mId = 0;
	std::string mTitle{};
	time_point mTime{};
	duration mDuration{};
};

// The schedule model used by the toolbar and the calendar renderer.
struct Schedule {
	std::vector<TimeBlock> mEvents{};
};

struct ScheduleSocketBridge {
	static constexpr std::string_view FetchAction = "schedule.get";
	static constexpr std::string_view BlocksAction = "schedule.blocks";

	static TimeBlock fromJson(const glz::generic& block) {
		TimeBlock result;

		if (block.contains("id")) {
			result.mId = static_cast<uint64_t>(block["id"].get<double>());
		}

		if (block.contains("title")) {
			result.mTitle = block["title"].get_string();
		}

		const auto startUnix = block.contains("start_unix") ? static_cast<int64_t>(block["start_unix"].get<double>()) : int64_t{ 0 };
		const auto durationMinutes = block.contains("duration_minutes") ? static_cast<int64_t>(block["duration_minutes"].get<double>()) : int64_t{ 0 };

		result.mTime = TimeBlock::clock::time_point{ std::chrono::seconds{ startUnix } };
		result.mDuration = std::chrono::minutes{ durationMinutes };
		return result;
	}

	static uint64_t ensureTimeBlockId(uint64_t id) {
		if (id == 0) {
			id = mNextGeneratedTimeBlockId++;
		} else {
			mNextGeneratedTimeBlockId = std::max(mNextGeneratedTimeBlockId, id + 1);
		}
		return id;
	}

	static inline uint64_t mNextGeneratedTimeBlockId = 10000;
};

// Every visible day gets a fixed-width column so horizontal interpolation can
// slide the whole grid at a predictable rate.
static constexpr float DayWidth = 220.0f;

// Toolbar state is intentionally tiny for now: it only needs to remember which
// event the top controls are currently editing.
struct ScheduleEditorState {
	std::size_t mSelectedEvent = 0;

	enum struct EditorView {
		SCHEDULE,
		HOUR
	};
	EditorView mView = EditorView::SCHEDULE;
};
static inline ScheduleEditorState gScheduleEditorState{};

// CalendarImpl owns the schedule view itself: it translates time into pixels,
// renders the grid and events, and responds to mouse wheel navigation.
struct CalendarImpl {
	using clock = std::chrono::system_clock;
	using duration = clock::duration;
	using time_point = clock::time_point;
	using day_point = std::chrono::time_point<clock, date::days>;

	static constexpr float CornerRadius = 5.0f;
	static constexpr float Padding = 12.0f;
	static constexpr float HeaderHeight = 44.0f;
	static constexpr float HourLabelWidth = 54.0f;
	static constexpr float EventInset = 6.0f;
	static constexpr float EventMinHeight = 48.0f;
	static constexpr float DayScrollAnimSpeed = 5.0f;
	static constexpr float VerticalScrollMinutesPerTick = 10.0f;
	static constexpr int HoursPerDay = 24;

	static void requestSchedule(sui::Websocket* ws) {
		if (ws == nullptr) {
			return;
		}
		ws->template send_action<"schedule.get">();
	}

	static void replaceSchedule(std::vector<TimeBlock> events) {
		for (auto& event : events) {
			event.mId = ScheduleSocketBridge::ensureTimeBlockId(event.mId);
		}
#ifndef SUI_PLATFORM_WEB
		std::unique_lock lock{ mScheduleLock };
#endif
		mSchedule.mEvents = std::move(events);
		if (mSchedule.mEvents.empty()) {
			gScheduleEditorState.mSelectedEvent = 0;
		} else {
			gScheduleEditorState.mSelectedEvent = std::min(gScheduleEditorState.mSelectedEvent, mSchedule.mEvents.size() - 1);
		}
	}

	template<typename Fn>
	static decltype(auto) withScheduleRead(Fn&& fn) {
#ifndef SUI_PLATFORM_WEB
		std::shared_lock lock{ mScheduleLock };
#endif
		return std::forward<Fn>(fn)(mSchedule);
	}

	template<typename Fn>
	static decltype(auto) withScheduleWrite(Fn&& fn) {
#ifndef SUI_PLATFORM_WEB
		std::unique_lock lock{ mScheduleLock };
#endif
		return std::forward<Fn>(fn)(mSchedule);
	}

	// Horizontal scroll is expressed in "days", but the rest of the calendar still
	// wants a single time_point anchor. This converts the animated day offset back
	// into a clock duration so both axes move through the same timeline.
	[[nodiscard]] duration dayOffsetDuration(float dayOffset) const {
		return std::chrono::duration_cast<duration>(std::chrono::duration<double>{ static_cast<double>(dayOffset) * 24.0 * 60.0 * 60.0 });
	}

	// The base anchor is the vertical/time-of-day scroll only. We keep this stable
	// so horizontal interpolation can slide the view without re-snapping the layout.
	[[nodiscard]] time_point baseTime() const {
		return clock::now() + mVerticalTimeScrolled;
	}

	[[nodiscard]] time_point focusTime() const {
		return baseTime() + dayOffsetDuration(mAnimatedDayOffset);
	}

	// Blend the day offset toward its target so left/right scroll glides rather than
	// jumping a whole day in a single frame.
	void animate(Drawing& drawing) const {
		const float blend = 1.0f - std::pow(0.5f, static_cast<float>(drawing.getDeltaTime().count()) * DayScrollAnimSpeed);
		mAnimatedDayOffset = glm::lerp(mAnimatedDayOffset, mTargetDayOffset, blend);
	}

	[[nodiscard]] day_point dayFloor(time_point tp) const {
		return date::floor<date::days>(tp);
	}

	// A normalized [0, 1) value telling us where a time lands within its day.
	// This is the single value used to place events and the now marker vertically.
	[[nodiscard]] float dayFraction(time_point tp) const {
		const auto dayStart = dayFloor(tp);
		const auto sinceMidnight = std::chrono::duration_cast<std::chrono::seconds>(tp - dayStart);
		constexpr auto DaySeconds = std::chrono::seconds{ 24 * 60 * 60 };
		return static_cast<float>(sinceMidnight.count()) / static_cast<float>(DaySeconds.count());
	}

	[[nodiscard]] glm::vec2 gridMin(Layout& lyt) const {
		return lyt.min() + glm::vec2{ Padding + HourLabelWidth, Padding + HeaderHeight };
	}

	[[nodiscard]] glm::vec2 gridMax(Layout& lyt) const {
		return lyt.max() - glm::vec2{ Padding, Padding };
	}

	[[nodiscard]] glm::vec2 gridSize(Layout& lyt) const {
		return glm::max(gridMax(lyt) - gridMin(lyt), glm::vec2{ 0.0f });
	}

	[[nodiscard]] float hourHeight(Layout& lyt) const {
		return gridSize(lyt).y / static_cast<float>(HoursPerDay);
	}

	// We size the view by whole day columns rather than by schedule content so the
	// timeline remains stable as events are added or removed.
	[[nodiscard]] int visibleDayCount(Layout& lyt) const {
		const float usableWidth = gridSize(lyt).x;
		return std::max(1, static_cast<int>(std::ceil(usableWidth / DayWidth)));
	}

	[[nodiscard]] int animatedWholeDayOffset() const {
		return static_cast<int>(std::floor(mAnimatedDayOffset));
	}

	[[nodiscard]] float animatedDayFraction() const {
		return mAnimatedDayOffset - static_cast<float>(animatedWholeDayOffset());
	}

	// The visible range uses the whole-day portion of the horizontal scroll. The
	// fractional remainder is applied later in dayX() so the grid can slide smoothly.
	[[nodiscard]] day_point firstVisibleDay(Layout& lyt) const {
		const int days = visibleDayCount(lyt);
		return dayFloor(baseTime()) + date::days{ animatedWholeDayOffset() } - date::days{ days / 2 };
	}

	// Every day column shares the same fractional slide so the entire calendar moves
	// like a single pane during horizontal interpolation.
	[[nodiscard]] float dayX(Layout& lyt, day_point day) const {
		const auto index = (day - firstVisibleDay(lyt)).count();
		return gridMin(lyt).x + ((static_cast<float>(index) - animatedDayFraction()) * DayWidth);
	}

	[[nodiscard]] float timeY(Layout& lyt, time_point tp) const {
		return gridMin(lyt).y + (dayFraction(tp) * gridSize(lyt).y);
	}

	[[nodiscard]] std::string dayLabel(day_point day) const {
		static constexpr std::array Weekdays{
			"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"
		};

		const auto ymd = date::year_month_day{ day };
		const auto weekday = date::weekday{ day };
		const auto weekdayIndex = weekday.c_encoding();
		return std::format(
			"{} {:02d}/{:02d}",
			Weekdays.at(static_cast<std::size_t>(weekdayIndex)),
			static_cast<unsigned>(ymd.month()),
			static_cast<unsigned>(ymd.day())
		);
	}

	[[nodiscard]] std::string timeLabel(time_point tp) const {
		const auto dayStart = dayFloor(tp);
		const auto minutesSinceMidnight = std::chrono::duration_cast<std::chrono::minutes>(tp - dayStart).count();
		const int hour24 = static_cast<int>(minutesSinceMidnight / 60);
		const int minute = static_cast<int>(minutesSinceMidnight % 60);
		const int hour12 = (hour24 % 12 == 0) ? 12 : (hour24 % 12);
		const char* suffix = hour24 >= 12 ? "PM" : "AM";
		return std::format("{:02d}:{:02d} {}", hour12, minute, suffix);
	}

	// Convert a scheduled event into a clipped on-screen rectangle. This keeps the
	// calendar math in one place so drawEvents() only needs to render the result.
	[[nodiscard]] std::optional<glm::vec4> eventRect(Layout& lyt, const TimeBlock& event) const {
		const auto startDay = dayFloor(event.mTime);
		const auto firstDay = firstVisibleDay(lyt);
		const auto lastDay = firstDay + date::days{ visibleDayCount(lyt) };
		if (startDay < firstDay || startDay > lastDay) {
			return std::nullopt;
		}

		const float x0 = dayX(lyt, startDay) + EventInset;
		const float x1 = x0 + DayWidth - (EventInset * 2.0f);
		const float y0 = timeY(lyt, event.mTime);
		const auto minimumDuration = std::chrono::duration_cast<duration>(std::chrono::minutes{ 15 });
		const auto eventDuration = std::max(event.mDuration, minimumDuration);
		const float desiredHeight = std::max(timeY(lyt, event.mTime + eventDuration) - y0, EventMinHeight);
		float top = y0;
		float bottom = y0 + desiredHeight;
		// Keep short events readable by preserving a minimum card height and shifting
		// them back into frame instead of letting the label overflow off the bottom.
		if (bottom > gridMax(lyt).y) {
			top -= bottom - gridMax(lyt).y;
			bottom = gridMax(lyt).y;
		}
		if (top < gridMin(lyt).y) {
			bottom += gridMin(lyt).y - top;
			top = gridMin(lyt).y;
		}
		bottom = std::min(bottom, gridMax(lyt).y);
		if (bottom <= top) {
			return std::nullopt;
		}

		return glm::vec4{ x0, top, x1, bottom };
	}

	void calcLayout(Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
		lyt.mMinSize = glm::vec2{ (DayWidth * 3.0f) + HourLabelWidth + (Padding * 2.0f), 520.0f };
	}

	// The frame is drawn separately from the content so we can clip the moving grid
	// and events without losing the outer border.
	void drawFrame(Drawing& drawing, Layout& lyt) const {
		Drawing fill = drawing.derive();
		fill.draw<RectRounded>(lyt.min(), lyt.max(), CornerRadius, Colors::BLACK.lerp(Colors::TRANSPARENT, 0.15f));

		Drawing border = drawing.derive();
		border.draw<RectRounded>(lyt.min(), lyt.max(), CornerRadius, Colors::WHITE);

		Drawing borderMask = border.mask();
		borderMask.draw<RectRounded>(lyt.min() + glm::vec2{ 2.0f }, lyt.max() - glm::vec2{ 2.0f }, CornerRadius, Colors::BLACK);

		drawing.draw<Drawing>(fill);
		drawing.draw<Drawing>(border, borderMask);
	}

	// The grid pass draws day dividers, hour dividers, and the highlighted day.
	// Event blocks are rendered later so they sit on top of this scaffold.
	void drawGrid(Drawing& drawing, Layout& lyt) const {
		Drawing grid = drawing.derive();
		const auto firstDay = firstVisibleDay(lyt);
		const int dayCount = visibleDayCount(lyt);
		const float left = gridMin(lyt).x;
		const float right = gridMax(lyt).x;
		const float top = gridMin(lyt).y;
		const float bottom = gridMax(lyt).y;
		const float hourStep = hourHeight(lyt);
		const auto focusedDay = dayFloor(baseTime()) + date::days{ static_cast<int>(std::round(mAnimatedDayOffset)) };

		for (int dayIndex = 0; dayIndex <= dayCount; ++dayIndex) {
			const auto day = firstDay + date::days{ dayIndex };
			const float x = dayX(lyt, day);
			if (x > right + DayWidth || x < left - DayWidth) {
				continue;
			}
			const bool isFocused = day == focusedDay;
			if (isFocused) {
				grid.draw<RectRounded>(
					glm::vec2{ x + 2.0f, top },
					glm::vec2{ std::min(x + DayWidth - 2.0f, right), bottom },
					4.0f,
					Colors::RED.lerp(Colors::TRANSPARENT, 0.7f)
				);
			}

			grid.draw<Line>(glm::vec2{ x, top }, glm::vec2{ x, bottom }, Colors::WHITE.lerp(Colors::TRANSPARENT, 0.55f));
			grid.draw<Text>(glm::vec2{ x + 6.0f, lyt.min().y + Padding }, dayLabel(day), 16.0f, day == focusedDay ? Colors::RED : Colors::WHITE);
		}

		for (int hour = 0; hour <= HoursPerDay; ++hour) {
			const float y = top + (hourStep * static_cast<float>(hour));
			if (y > bottom + 0.5f) {
				continue;
			}

			const auto labelHour = hour % 24;
			const auto suffix = labelHour >= 12 ? "PM" : "AM";
			const auto hour12 = (labelHour % 12 == 0) ? 12 : (labelHour % 12);
			grid.draw<Text>(
				glm::vec2{ lyt.min().x + Padding, std::max(lyt.min().y + Padding, y - 8.0f) },
				std::format("{} {}", hour12, suffix),
				14.0f,
				Colors::WHITE.lerp(Colors::TRANSPARENT, 0.25f)
			);
			grid.draw<Line>(glm::vec2{ left, y }, glm::vec2{ right, y }, Colors::WHITE.lerp(Colors::TRANSPARENT, 0.75f));
		}
	}

	// The red line marks the exact "currently viewed" time after both scroll axes
	// are applied, so it acts as feedback for the combined time anchor.
	void drawNowMarker(Drawing& drawing, Layout& lyt) const {
		const auto viewedTime = focusTime();
		const auto today = dayFloor(viewedTime);
		const auto firstDay = firstVisibleDay(lyt);
		const int index = static_cast<int>((today - firstDay).count());
		if (index < -1 || index > visibleDayCount(lyt)) {
			return;
		}

		const float x = dayX(lyt, today);
		const float y = timeY(lyt, viewedTime);
		const float right = std::min(x + DayWidth, gridMax(lyt).x);
		drawing.draw<Line>(glm::vec2{ x, y }, glm::vec2{ right, y }, Colors::RED);
		drawing.draw<Text>(glm::vec2{ x + 8.0f, std::max(gridMin(lyt).y, y - 22.0f) }, timeLabel(viewedTime), 14.0f, Colors::RED);
	}

	// Events are drawn after the grid so their cards and labels remain readable.
	void drawEvents(Drawing& drawing, Layout& lyt) const {
		withScheduleRead([&](const Schedule& schedule) {
			for (const auto& event : schedule.mEvents) {
				const auto rect = eventRect(lyt, event);
				if (!rect.has_value()) {
					continue;
				}

				const glm::vec2 min{ rect->x, rect->y };
				const glm::vec2 max{ rect->z, rect->w };
				drawing.draw<RectRounded>(min, max, 6.0f, Colors::RED.lerp(Colors::WHITE, 0.35f));
				drawing.draw<Text>(min + glm::vec2{ 8.0f, 6.0f }, event.mTitle, 15.0f, Colors::WHITE);
				drawing.draw<Text>(min + glm::vec2{ 8.0f, 24.0f }, timeLabel(event.mTime), 13.0f, Colors::WHITE.lerp(Colors::TRANSPARENT, 0.2f));
			}
		});
	}

	void on(WSConnectedEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		requestSchedule(event->mWS);
	}

	void init() {
		auto& app = reinterpret_cast<DashboardApp&>(App::inst());
		if (app.mBackendSocket.has_value()) {
			requestSchedule(&app.mBackendSocket.value());
		}
	}

	void on(WSActionEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		if (event->mAction != ScheduleSocketBridge::BlocksAction) {
			return;
		}
		if (!event->mData.contains("blocks") || !event->mData["blocks"].is_array()) {
			return;
		}

		std::vector<TimeBlock> events;
		for (const auto& block : event->mData["blocks"].get_array()) {
			events.emplace_back(ScheduleSocketBridge::fromJson(block));
		}
		replaceSchedule(std::move(events));
	}

	void draw(Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
		animate(drawing);
		drawFrame(drawing, lyt);

		Drawing content = drawing.derive();
		drawGrid(content, lyt);
		drawEvents(content, lyt);
		drawNowMarker(content, lyt);

		Drawing contentMask = content.mask();
		contentMask.draw<Rect>(glm::vec2{}, contentMask.getResolution(), Colors::BLACK);
		contentMask.draw<RectRounded>(lyt.min() + glm::vec2{ 2.0f }, lyt.max() - glm::vec2{ 2.0f }, CornerRadius, Colors::WHITE);

		drawing.draw<Drawing>(content, contentMask);
	}

	void on(MouseScroll* event, auto& state, Layout& lyt, auto& wrapper) {
		if (!lyt.overlaps(event->mPosition)) {
			return;
		}

		if (event->mScroll.x != 0.0f) {
			mTargetDayOffset -= event->mScroll.x;
		}

		// Incremental scrolling of 15 minutes
		if (event->mScroll.y != 0.0f) {
			const auto steps = event->mScroll.y;
			mVerticalTimeScrolled -= std::chrono::minutes{ static_cast<int>(steps * 15.0f) };
		}
	    // original scrolling
		/*if (event->mScroll.y != 0.0f) {
			// Vertical scroll is intentionally finer grained than horizontal scroll so
			// we can scrub within a day without overshooting whole blocks of time.
			mVerticalTimeScrolled -= std::chrono::minutes{ static_cast<int>(std::round(event->mScroll.y * VerticalScrollMinutesPerTick)) };
		}
		*/
	}

	// Jump the viewed time to a specific event. We update the vertical anchor and
	// horizontal day target separately so button-based selection reuses the same
	// smooth horizontal animation as mouse-wheel day navigation.
	void focusOn(time_point tp) const {
		const auto now = clock::now();
		mVerticalTimeScrolled = tp - now;
		mTargetDayOffset = 0.0f;
		mAnimatedDayOffset = 0.0f;
	}

	static inline float mTargetDayOffset = 0.0f;
	static inline float mAnimatedDayOffset = 0.0f;
	static inline duration mVerticalTimeScrolled{};
	static inline Schedule mSchedule{};
#ifndef SUI_PLATFORM_WEB
	static inline std::shared_mutex mScheduleLock{};
#endif
};
static constexpr CalendarImpl Calendar;

// Small utility helpers shared by the toolbar buttons and the summary view.
struct ScheduleSelectionHelpers {
	static std::size_t clampSelected(std::size_t index) {
		return CalendarImpl::withScheduleRead([&](const Schedule& schedule) {
			if (schedule.mEvents.empty()) {
				return std::size_t{ 0 };
			}
			return std::min(index, schedule.mEvents.size() - 1);
		});
	}

	static TimeBlock makeNewEvent() {
		// New items start near the currently viewed time so adding while scrolled to
		// a specific day/hour feels anchored to what the user is looking at.
		return {
			ScheduleSocketBridge::ensureTimeBlockId(0),
			"New Block",
			Calendar.focusTime() + std::chrono::minutes{ 30 },
			std::chrono::minutes{ 60 }
		};
	}

	static std::optional<TimeBlock> selectedEvent(std::size_t index) {
		return CalendarImpl::withScheduleRead([&](const Schedule& schedule) -> std::optional<TimeBlock> {
			if (schedule.mEvents.empty()) {
				return std::nullopt;
			}
			return schedule.mEvents.at(std::min(index, schedule.mEvents.size() - 1));
		});
	}
};

struct ScheduleSummaryImpl {
	void calcLayout(Drawing& drawing, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
		lyt.mMinSize = glm::vec2{ 320.0f, 56.0f };
	}

	// The summary acts like a tiny inspector: it reflects whichever event the
	// toolbar currently targets so users have context while clicking the buttons.
	void draw(Drawing& drawing, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
		Drawing content = drawing.derive();
		content.draw<Rect>(lyt.min(), lyt.max(), CardColor.lerp(Colors::WHITE, 0.1f));

		const auto maybeSelected = CalendarImpl::withScheduleRead([&](const Schedule& schedule) -> std::optional<std::pair<TimeBlock, std::size_t>> {
			if (schedule.mEvents.empty()) {
				return std::nullopt;
			}

			state.mSelectedEvent = std::min(state.mSelectedEvent, schedule.mEvents.size() - 1);
			return std::pair{ schedule.mEvents.at(state.mSelectedEvent), schedule.mEvents.size() };
		});

		if (!maybeSelected.has_value()) {
			content.draw<Text>(lyt.min() + glm::vec2{ 10.0f, 10.0f }, "No schedule items", 15.0f, Colors::WHITE);
			content.draw<Text>(lyt.min() + glm::vec2{ 10.0f, 28.0f }, "Use + Add to create one.", 13.0f, Colors::GRAY);
			drawing.draw<Drawing>(content);
			return;
		}

		const auto& [selected, totalEvents] = maybeSelected.value();
		const auto minutes = std::chrono::duration_cast<std::chrono::minutes>(selected.mDuration).count();

		content.draw<Text>(
			lyt.min() + glm::vec2{ 10.0f, 10.0f },
			std::format("Selected: {} ({}/{})", selected.mTitle, state.mSelectedEvent + 1, totalEvents),
			15.0f,
			Colors::WHITE
		);
		content.draw<Text>(
			lyt.min() + glm::vec2{ 10.0f, 30.0f },
			std::format("{} for {} min", Calendar.timeLabel(selected.mTime), minutes),
			13.0f,
			Colors::GRAY.lerp(Colors::WHITE, 0.5f)
		);

		drawing.draw<Drawing>(content);
	}
};
static constexpr ScheduleSummaryImpl ScheduleSummary;

struct SetItem {
	std::string mTitle{};
	Layout mLayout{};
	bool mHovered = false;
	float mHoveredProg = 0.0f;
	std::optional<glm::vec2> mDragOffset;
	std::optional<glm::vec2> mRemoteDragOffset;

	[[nodiscard]] bool isDragging() const {
		return mDragOffset.has_value();
	}

	[[nodiscard]] bool isRemotelyDragging() const {
		return mRemoteDragOffset.has_value();
	}

	[[nodiscard]] bool isAnyDragging() const {
		return isDragging() || isRemotelyDragging();
	}

	[[nodiscard]] glz::generic toJson() const {
		glz::generic json;
		json["title"] = mTitle;
		if (isDragging()) {
			const auto pos = mLayout.pos();
			json["drag_position"]["x"] = pos.x;
			json["drag_position"]["y"] = pos.y;
			json["drag_offset"]["x"] = mDragOffset->x;
			json["drag_offset"]["y"] = mDragOffset->y;
		}
		return json;
	}

	void update(Drawing& d) {
		if (mHovered) {
			mHoveredProg += static_cast<float>(d.getDeltaTime().count()) * 8.0f;
		} else {
			mHoveredProg -= static_cast<float>(d.getDeltaTime().count()) * 8.0f;
		}
		mHoveredProg = std::clamp(mHoveredProg, 0.0f, 1.0f);
	}
};

struct SetEditState {
	static constexpr std::size_t BrowseDisplayLimit = 10;
	static constexpr std::string_view SetsAction = "schedule.sets";

	std::string mQueryText = "";
	uint64_t mTimeBlockId = 0;

	// The set items in the set being made
	std::vector<SetItem> mSet{};
	// The available set items to choose from (the songs in the library basically)
	std::vector<SetItem> mAvailable{};

	static sui::Websocket* backendSocket() {
		auto& app = reinterpret_cast<DashboardApp&>(App::inst());
		if (!app.mBackendSocket.has_value()) {
			return nullptr;
		}
		return &app.mBackendSocket.value();
	}

	void openTimeBlock(uint64_t timeBlockId, sui::Websocket* ws = backendSocket()) {
		mTimeBlockId = timeBlockId;
		mSet.clear();
		mAvailable.clear();
		mQueryText.clear();
		requestCurrentSet(ws);
	}

	void requestCurrentSet(sui::Websocket* ws = backendSocket()) const {
		if (ws == nullptr || mTimeBlockId == 0) {
			return;
		}

		glz::generic json;
		json["time_block_id"] = static_cast<double>(mTimeBlockId);
		ws->template send_action<"schedule.sets.get">(json);
	}

	void syncCurrentSet(sui::Websocket* ws = backendSocket()) const {
		if (ws == nullptr || mTimeBlockId == 0) {
			return;
		}

		glz::generic json;
		json["time_block_id"] = static_cast<double>(mTimeBlockId);
		glz::generic::array_t items;
		for (const auto& item : mSet) {
			items.emplace_back(item.toJson());
		}
		json["items"] = items;
		ws->template send_action<"schedule.sets.set">(json);
	}

	void applyRemoteSet(uint64_t timeBlockId, const glz::generic& items) {
		if (timeBlockId == 0 || timeBlockId != mTimeBlockId) {
			return;
		}

		if (!items.is_array()) {
			return;
		}

		const bool localDragInProgress = std::ranges::any_of(mSet, [](const SetItem& item) {
			return item.isDragging();
		});

		std::vector<SetItem> updatedSet;
		updatedSet.reserve(items.get_array().size());

		std::size_t index = 0;
		for (const auto& item : items.get_array()) {
			std::string title{};
			std::optional<glm::vec2> dragPosition;
			std::optional<glm::vec2> remoteDragOffset;
			if (item.is_string()) {
				title = item.get_string();
			} else if (item.is_object()) {
				if (!item.contains("title")) {
					continue;
				}
				title = item["title"].get_string();
				if (item.contains("drag_position") && item["drag_position"].is_object()) {
					const auto& pos = item["drag_position"];
					if (pos.contains("x") && pos.contains("y")) {
						dragPosition = glm::vec2{
							static_cast<float>(pos["x"].get<double>()),
							static_cast<float>(pos["y"].get<double>())
						};
					}
				}
				if (item.contains("drag_offset") && item["drag_offset"].is_object()) {
					const auto& offset = item["drag_offset"];
					if (offset.contains("x") && offset.contains("y")) {
						remoteDragOffset = glm::vec2{
							static_cast<float>(offset["x"].get<double>()),
							static_cast<float>(offset["y"].get<double>())
						};
					}
				}
			} else {
				continue;
			}
			if (!title.empty()) {
				SetItem setItem{};
				if (index < mSet.size()) {
					setItem = mSet.at(index);
				}
				setItem.mTitle = title;

				// If this client is actively dragging, preserve local widget positions and
				// only accept list/title changes from the remote payload.
				if (!localDragInProgress && dragPosition.has_value()) {
					setItem.mLayout.setPos(*dragPosition);
				}
				setItem.mRemoteDragOffset = localDragInProgress ? setItem.mRemoteDragOffset : remoteDragOffset;
				updatedSet.emplace_back(std::move(setItem));
			}
			index++;
		}

		mSet = std::move(updatedSet);
	}

	void search(auto* ws, std::string_view query) {
		mAvailable.resize(0);
		glz::generic json;
		json["query"] = query;
		ws->template send_action<"search.query">(json);
	}

	[[nodiscard]] bool shouldCondenseBrowseResults() const {
		return mAvailable.size() > BrowseDisplayLimit;
	}

	void moveSetItemToAvailable(std::size_t index) {
		if (index >= mSet.size()) {
			return;
		}
		mAvailable.emplace_back(mSet.at(index));
		mSet.erase(mSet.begin() + static_cast<std::ptrdiff_t>(index));
	}

	void moveAvailableItemToSet(std::size_t index) {
		if (index >= mAvailable.size()) {
			return;
		}
		mSet.emplace_back(mAvailable.at(index));
		mAvailable.erase(mAvailable.begin() + static_cast<std::ptrdiff_t>(index));
	}

	void addSearchResult(const Song& song) {
		if (song.title.empty() and song.artist.empty()) {
			return;
		}
		mAvailable.emplace_back(std::format("{}-{}", song.title, song.artist));
	}
};
static inline SetEditState gSetEditState{};

static constexpr float setEntryHeight = 50.0f;
static constexpr float setEntrySpacing = 5.0f;
namespace SetEditUI {
	static void drawItems(Drawing& d, Layout& lyt, std::vector<SetItem>& items) {
		for (std::size_t i = 0; i < items.size(); i++) {
			auto& item = items.at(i);
			item.update(d);
			item.mLayout.setSize(glm::vec2{ lyt.size().x, setEntryHeight });

			const auto titleSize = d.calc<TextSize>(item.mTitle, 16.0f);
			const auto textPos = item.mLayout.pos() + glm::vec2{ 5.0f, (setEntryHeight * 0.5f) - (titleSize.y * 0.5f) };

			d.draw<RectRounded>(item.mLayout.min(), item.mLayout.max(), 5.0f, Colors::BLACK.lerp(Colors::GRAY, item.mHoveredProg));
			d.draw<Text>(textPos, item.mTitle, 16.0f, Colors::WHITE);

			if (not item.isAnyDragging()) {
				const float blend = 1.0f - std::pow(0.5f, d.getDeltaTime().count() * 16.0f);
				const auto targetPos = lyt.pos() + glm::vec2{ 0.0f, (setEntryHeight + setEntrySpacing) * static_cast<float>(i) };
				item.mLayout.setPos(glm::lerp(item.mLayout.pos(), targetPos, blend));
			}
		}
	}

	static bool onMouseMotion(MouseMotion* event, Layout& lyt, std::vector<SetItem>& items, auto&& onTransfer) {
		for (std::size_t i = 0; i < items.size(); i++) {
			auto& item = items.at(i);
			if (item.mDragOffset.has_value()) {
				item.mLayout.setPos(event->mPosition - item.mDragOffset.value());
				if (onTransfer(item, i)) {
					return true;
				}

				const auto offset = item.mLayout.min() - lyt.min();
				auto idx = offset.y / setEntryHeight;
				idx = std::clamp(static_cast<int>(idx), 0, static_cast<int>(items.size() - 1));
				if (static_cast<std::size_t>(idx) != i) {
					std::swap(items[idx], items[i]);
				}
				return true;
			}

			item.mHovered = item.mLayout.overlaps(event->mPosition);
		}

		return false;
	}

	static bool onMouseButton(MouseButton* event, std::vector<SetItem>& items) {
		if (not event->mPressed) {
			bool changed = false;
			for (auto& item : items) {
				changed = changed || item.mDragOffset.has_value();
				item.mDragOffset.reset();
			}
			return changed;
		}

		for (auto& item : items) {
			if (item.mHovered) {
				item.mDragOffset.emplace(event->mPosition - item.mLayout.min());
				return false;
			}
		}

		return false;
	}

	static void drawTooManySongsMessage(Drawing& d, auto& state, Layout& lyt) {
		auto label = Control.of(CenterContainer).with<[] {
			return Control.of(Label.text<"Too many songs to display. Please enter a search query.">());
		}>();
		label.layout().setMin(lyt.min());
		label.layout().setMax(lyt.max());
		label.calcLayout(d, state);
		label.draw(d, state);
	}
}

struct SetListEditImpl {
	void draw(Drawing& d, auto& state, auto& lyt, auto& wrapper) {
		SetEditUI::drawItems(d, lyt, gSetEditState.mSet);
	}

	void on(MouseMotion* event, auto& state, auto& lyt, auto& wrapper) {
		if (SetEditUI::onMouseMotion(event, lyt, gSetEditState.mSet, [&] (SetItem& item, std::size_t index) {
			if (event->mPosition.x > lyt.max().x) {
				gSetEditState.moveSetItemToAvailable(index);
				gSetEditState.syncCurrentSet();
				return true;
			}

			return false;
		})) {
			gSetEditState.syncCurrentSet();
		}
	}

	void on(MouseButton* event, auto& state, auto& lyt, auto& wrapper) {
		if (SetEditUI::onMouseButton(event, gSetEditState.mSet)) {
			gSetEditState.syncCurrentSet();
		}
	}
};
static constexpr SetListEditImpl SetListEdit;

struct SetSongBrowseImpl {
	void draw(Drawing& d, auto& state, auto& lyt, auto& wrapper) {
		if (gSetEditState.shouldCondenseBrowseResults()) {
			SetEditUI::drawTooManySongsMessage(d, state, lyt);
			return;
		}

		SetEditUI::drawItems(d, lyt, gSetEditState.mAvailable);
	}

	void on(MouseMotion* event, auto& state, auto& lyt, auto& wrapper) {
		if (gSetEditState.shouldCondenseBrowseResults()) {
			return;
		}

		if (SetEditUI::onMouseMotion(event, lyt, gSetEditState.mAvailable, [&] (const SetItem& item, const std::size_t index) {
			if (event->mPosition.x < lyt.pos().x) {
				gSetEditState.moveAvailableItemToSet(index);
				gSetEditState.syncCurrentSet();
				return true;
			}

			return false;
		})) {
			gSetEditState.syncCurrentSet();
		}
	}

	void on(MouseButton* event, auto& state, auto& lyt, auto& wrapper) {
		if (gSetEditState.shouldCondenseBrowseResults()) {
			return;
		}
		SetEditUI::onMouseButton(event, gSetEditState.mAvailable);
	}

	void on(WSConnectedEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		gSetEditState.requestCurrentSet(event->mWS);
	}

	void on(WSActionEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		if (event->mAction == SetEditState::SetsAction) {
			if (!event->mData.contains("time_block_id") || !event->mData.contains("items")) {
				return;
			}
			gSetEditState.applyRemoteSet(
				static_cast<uint64_t>(event->mData["time_block_id"].get<double>()),
				event->mData["items"]
			);
			return;
		}

		if (event->mAction == "search.result") {
			auto data = event->mData;
			Song song;
			if (data.contains("title")) {
				song.title = data["title"].get_string();
			}
			if (data.contains("artist")) {
				song.artist = data["artist"].get_string();
			}
			gSetEditState.addSearchResult(song);
		}
	}
};
static constexpr SetSongBrowseImpl SetSongBrowse;

// ScheduleTab is split into a few vertical regions:
// 1. a toolbar card for schedule editing actions and selected-item context
// 2. the calendar card itself
// 3. a switch to the hour editor
static constexpr auto ScheduleTab = Control.use<&gScheduleEditorState>().of(SwitchContainer.vertical().uses<&ScheduleEditorState::mView>()).with<[] {
	return Control.of(MarginContainer.margin<glm::vec4{10.0f}>()).with<[] {
		return Control.of(VContainer).with<Shrink, [] {
			return Control.of(CardContainer.color<CardColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(HContainer).with<Shrink, [] {
						return Control.of(CenterContainer).with<[] {
							return Control.of(VContainer).with<Shrink, [] {
								return Control.of(HContainer).with<Shrink, [] {
									return Control.of(TextButton.text<"< Prev">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleRead([&](const Schedule& schedule) {
											if (schedule.mEvents.empty() || state.mSelectedEvent == 0) {
												return;
											}
											state.mSelectedEvent--;
											Calendar.focusOn(schedule.mEvents.at(state.mSelectedEvent).mTime);
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"Next >">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleRead([&](const Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											state.mSelectedEvent = std::min(state.mSelectedEvent + 1, schedule.mEvents.size() - 1);
											Calendar.focusOn(schedule.mEvents.at(state.mSelectedEvent).mTime);
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 12.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"+ Add">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											schedule.mEvents.emplace_back(ScheduleSelectionHelpers::makeNewEvent());
											state.mSelectedEvent = schedule.mEvents.size() - 1;
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.color<Colors::RED>().text<"- Remove">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											schedule.mEvents.erase(schedule.mEvents.begin() + static_cast<std::ptrdiff_t>(state.mSelectedEvent));
											state.mSelectedEvent = schedule.mEvents.empty() ? 0 : std::min(state.mSelectedEvent, schedule.mEvents.size() - 1);
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 12.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"-15m">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											auto& selected = schedule.mEvents.at(state.mSelectedEvent);
											selected.mTime -= std::chrono::minutes{ 15 };
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"+15m">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											auto& selected = schedule.mEvents.at(state.mSelectedEvent);
											selected.mTime += std::chrono::minutes{ 15 };
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"Shorter">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											auto& selected = schedule.mEvents.at(state.mSelectedEvent);
											selected.mDuration = std::max(
												std::chrono::duration_cast<CalendarImpl::duration>(std::chrono::minutes{ 15 }),
												selected.mDuration - std::chrono::minutes{ 15 }
											);
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"Longer">().that<[](ButtonPressed* event, ScheduleEditorState& state, Layout& lyt, auto& wrapper) {
										CalendarImpl::withScheduleWrite([&](Schedule& schedule) {
											if (schedule.mEvents.empty()) {
												return;
											}
											auto& selected = schedule.mEvents.at(state.mSelectedEvent);
											selected.mDuration += std::chrono::minutes{ 15 };
										});
									}>());
								}>().with<Shrink, [] {
									return Control.of(Spacer.space<glm::vec2{ 8.0f }>());
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"Edit">().that<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
										if (const auto selected = ScheduleSelectionHelpers::selectedEvent(state.mSelectedEvent); selected.has_value()) {
											gSetEditState.openTimeBlock(selected->mId);
										}
										gScheduleEditorState.mView = ScheduleEditorState::EditorView::HOUR;
									}>());
								}>();
							}>();
						}>();
					}>().with<[] {
						return Control.of(Spacer);
					}>().with<[] {
						return Control.of(MinimumContainer.size<glm::vec2{ 320.0f, 56.0f }>()).with<[] {
							return Control.of(ScheduleSummary);
						}>();
					}>();
				}>();
			}>();
		}>().with<Shrink, [] {
			return Control.of(Spacer.space<glm::vec2{ 0.0f, 10.0f }>());
		}>().with<[] {
			return Control.of(CardContainer.color<CardColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 9.0f }>()).with<[] {
					return Control.of(Calendar);
				}>();
			}>();
		}>();
	}>();
}>().with<[] {
	return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
		return Control.of(HContainer).with<[] {
			return Control.of(VContainer).with<Shrink, [] {
				return Control.of(HContainer).with<[] {
					return Control.of(Label.text<"Edit Set">().align_x<AlignmentX::Left>());
				}>().with<[] { return Control.of(Spacer); }>().with<Shrink, [] {
					return Control.of(TextButton.text<"Back">().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
						gScheduleEditorState.mView = ScheduleEditorState::EditorView::SCHEDULE;
					}>>());
				}>();
			}>().with<Shrink, [] { return Control.of(Spacer); }>().with<[] {
				return Control.of(SetListEdit);
			}>();
		}>().with<Shrink, [] { return Control.of(Spacer); }>().with<[] {
			return Control.use<&gSetEditState>().of(VContainer).with<Shrink, [] {
				return Control.of(CardContainer.color<CardColor>()).with<[] {
					return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
						return Control.of(LineInput.uses<&SetEditState::mQueryText>().that<[] (LineChanged* event, auto& state, auto& lyt, auto& wrapper) {
							auto& app = reinterpret_cast<DashboardApp&>(App::inst());
							if (app.mBackendSocket.has_value())
								gSetEditState.search(&app.mBackendSocket.value(), event->mText);
						}>());
					}>();
				}>();
			}>().with<[] {
				return Control.of(SetSongBrowse);
			}>();
		}>();
	}>();
}>();
