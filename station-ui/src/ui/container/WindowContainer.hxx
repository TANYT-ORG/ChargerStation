/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/Rect.hxx>
#include <ui/container/FloatContainer.hxx>
#include <ui/container/HContainer.hxx>
#include <ui/common/Label.hxx>
#include <ui/pressable/IconButton.hxx>
#include <ui/Control.hxx>

#include <glm/glm.hpp>
#include <magic_enum/magic_enum.hpp>
#include <magic_enum/magic_enum_utility.hpp>

namespace sui {
	enum struct RectCorners : uint8_t {
		TL = 0,
		TR = 1,
		BL = 2,
		BR = 3
	};

	struct WindowContainerImpl {
		void calcTitleMin(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			using wrapper_type = std::decay_t<decltype(wrapper)>;
			static_assert(wrapper_type::num_children > 0, "WindowContainer needs at least 1 control for the window title (usually a Label)");
			mTitleMin = glm::vec2{ 10.0f };

			wrapper.template usingCell<0>([&](auto& cell) {
				mTitleMin = glm::max(mTitleMin, cell.control().layout().mSize);
			});
		}

		void calcContentMin(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			using wrapper_type = std::decay_t<decltype(wrapper)>;
			static_assert(wrapper_type::num_children > 1, "WindowContainer needs at least 1 control for the window content (usually a container)");
			mContentMin = glm::vec2{ 10.0f };

			wrapper.template usingCell<1>([&](auto& cell) {
				mContentMin = glm::max(mContentMin, cell.control().layout().mSize);
			});
		}

		void calcMinSize(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			calcTitleMin(drawing, state, layout, wrapper);
			calcContentMin(drawing, state, layout, wrapper);

			layout.mMinSize = glm::vec2{ 25.0f };
		}

		void calcSize(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			/*
			mNeededWindowSize = {};
			mNeededWindowSize.x = glm::max(mTitleMin.x, mContentMin.x);
			auto windowSize = getWindowSize();
			mNeededWindowSize.x = glm::max(mNeededWindowSize.x, windowSize.x);

			wrapper.forEach([&](auto& cell) {
				cell.control().layout().mSize.x = mNeededWindowSize.x;
				mNeededWindowSize.y += cell.control().layout().mSize.y;
			});
			mNeededWindowSize.y = glm::max(mNeededWindowSize.y, windowSize.y);
			*/
			wrapper.forEach([&](auto& cell) {
				cell.control().layout().mSize.x = getWindowSize().x;
			});
			// Set the content cell to the max size available
			wrapper.template usingCell<1>([&](auto& cell) {
				cell.control().layout().mSize.y = getWindowSize().y - mTitleMin.y;
			});
			if (glm::any(glm::lessThan(getWindowSize(), layout.mMinSize))) {
				setWindowSize(layout.mMinSize);
			}
		}

		void calcPos(auto& drawing, auto& state, auto& layout, auto& wrapper) {
			auto cursor = getWindowPos();
			wrapper.forEach([&](auto& cell) {
				cell.control().layout().mPos = cursor;
				cursor.y += cell.control().layout().mSize.y;
				cell.control().layout().mDrawPos = cell.control().layout().mPos;
			});
		}

		void draw(Drawing& drawing, auto& state, auto& layout, auto& wrapper) {
			// Mask the window rounding
			Drawing mask = drawing.derive(Drawing::Type::MASK);
			mask.draw<sdu::Rect>(glm::vec2{}, drawing.getResolution(), Colors::BLACK);
			mask.draw<RectRounded>(getWindowMin(), getWindowMax(), 5.0f, Colors::WHITE);

			Drawing content = drawing.derive();
			content.draw<sdu::Rect>(getWindowMin(), getWindowMax(), Colors::WHITE);
			wrapper.forEach([&](auto& cell) {
				cell.control().draw(content, state);
			});

			drawing.draw<sdu::Drawing>(content, mask);
			auto scale = drawing.getRenderScale();
			mRenderScale = glm::max(scale.x, scale.y);
		}

		void on(MouseButton* event, auto& state, auto& layout, auto& wrapper) {
			// Some french logic I think
			const auto windowPos = getWindowPos();
			const auto windowSize = getWindowSize();
			const auto tl = windowPos;
			const auto tr = windowPos + glm::vec2{ windowSize.x, 0.0f };
			const auto bl = windowPos + glm::vec2{ 0.0f, windowSize.y };
			const auto br = windowPos + windowSize;

			// "Erm copy pasting code is bad" stfu
			mResizing[0] = event->mPressed and glm::distance(tl, event->mPosition) < (5.0f * mRenderScale);
			mResizing[1] = event->mPressed and glm::distance(tr, event->mPosition) < (5.0f * mRenderScale);
			mResizing[2] = event->mPressed and glm::distance(bl, event->mPosition) < (5.0f * mRenderScale);
			mResizing[3] = event->mPressed and glm::distance(br, event->mPosition) < (5.0f * mRenderScale);

			if (glm::any(mResizing)) {
				return;
			}
			wrapper.template usingCell<0>([&](auto& cell) {
				auto& lyt = cell.control().layout();
				mDragging = event->mPressed and lyt.overlaps(event->mPosition);
				if (mDragging) {
					mDragOffset = event->mPosition - getWindowPos();
				}
			});
		}

		void on(MouseMotion* event, auto& state, auto& layout, auto& wrapper) {
			if (mDragging) {
				setWindowPos(event->mPosition - mDragOffset);
			}

			// Sometimes I be writing code and its just like
			// "Damn, I be disassociating with myself rn"
			// and suddenly ur not even having a natural human
			// experience anymore and its just what the fuck
			magic_enum::enum_for_each<RectCorners>([&](auto e) {
				static constexpr RectCorners corner = e;
				if (mResizing[std::to_underlying(corner)]) {
					setWindowCorner(corner, event->mPosition);
				}
			});
		}

		[[nodiscard]] glm::vec2 getWindowMin() const {
			return mWindowRect;
		}
		[[nodiscard]] glm::vec2 getWindowMax() const {
			return { mWindowRect.z, mWindowRect.w };
		}
		[[nodiscard]] glm::vec2 getWindowPos() const {
			return getWindowMin();
		}
		[[nodiscard]] glm::vec2 getWindowSize() const {
			return getWindowMax() - getWindowMin();
		}
		[[nodiscard]] glm::vec2 getWindowCorner(const RectCorners corner) const {
			switch (corner) {
			case RectCorners::TL:
				return getWindowMin();
			case RectCorners::TR:
				return getWindowMin() + glm::vec2{ mWindowRect.z, 0.0f };
			case RectCorners::BL:
				return getWindowMin() + glm::vec2{ 0.0f, mWindowRect.w };
			case RectCorners::BR:
				return getWindowMax();
			}
			return getWindowMin();
		}

		void setWindowRect(glm::vec4 rect) {
			mWindowRect = rect;
		}
		void setWindowMin(glm::vec2 min) {
			mWindowRect.x = min.x;
			mWindowRect.y = min.y;
		}
		void setWindowMax(glm::vec2 max) {
			mWindowRect.z = max.x;
			mWindowRect.w = max.y;
		}
		void setWindowPos(glm::vec2 pos) {
			auto windowSize = getWindowSize();
			setWindowMin(pos);
			setWindowMax(pos + windowSize);
		}
		void setWindowSize(glm::vec2 size) {
			setWindowMax(getWindowMin() + size);
		}
		void setWindowCorner(const RectCorners corner, const glm::vec2 v) {
			switch (corner) {
			case RectCorners::TL:
				mWindowRect.x = v.x;
				mWindowRect.y = v.y;
				break;
			case RectCorners::TR:
				mWindowRect.z = v.x;
				mWindowRect.y = v.y;
				break;
			case RectCorners::BL:
				mWindowRect.x = v.x;
				mWindowRect.w = v.y;
				break;
			case RectCorners::BR:
				mWindowRect.z = v.x;
				mWindowRect.w = v.y;
				break;
			}
		}

		glm::vec2 mTitleMin{ 10.0f };
		glm::vec2 mContentMin{ 10.0f };
		glm::vec2 mDragOffset{};
		bool mDragging = false; // If the window is being dragged
		glm::vec2 mNeededWindowSize{};
		glm::vec4 mWindowRect{}; // Region of the window (x,y = min) (z,w = max)
		glm::bvec4 mResizing{ false };
		float mRenderScale{ 1.0f };
	};

	static constexpr WindowContainerImpl WindowContainer;
}