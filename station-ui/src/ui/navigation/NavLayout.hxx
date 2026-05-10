/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/common.hpp>
#include <glm/vec2.hpp>

namespace sui {
	struct NavLayoutState {
		glm::vec2 mRemoveCursor{};
		glm::vec2 mMouseCursor{};
		std::optional<consteval_float> mDrag{};
		bool mPortrait = false;
		bool mSideFocus = false;
		bool mSideHovered = false;
		bool mMainHovered = false;
	};

	struct NavLayoutImpl {
		void calcSize(auto& ctx, auto& screen, auto& layout, auto& wrapper) {
			mState.mRemoveCursor = {};
			mState.mPortrait = layout.mSize.x < layout.mSize.y;

			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				// NavBar (top)
				if constexpr (cell_t::index == 0) {
					auto& ctlLyt = cell.control().layout();
					ctlLyt.mSize.x = layout.mSize.x;
					ctlLyt.mSize.y = glm::max(ctlLyt.mSize.y, ctlLyt.mMinSize.y);
					mState.mRemoveCursor.y = ctlLyt.mSize.y;
				// Side bar
				} else if constexpr (cell_t::index == 1) {
					auto& ctlLyt = cell.control().layout();
					ctlLyt.mSize.x = layout.mSize.x * 0.25f;
					ctlLyt.mSize.x = glm::max(ctlLyt.mSize.x, ctlLyt.mMinSize.x);
					mState.mRemoveCursor.x = ctlLyt.mSize.x;
					ctlLyt.mSize.y = layout.mSize.y - mState.mRemoveCursor.y;
				// Main cell                                                nnnm, m . .,,
				} else {
					auto& ctlLyt = cell.control().layout();
					ctlLyt.mSize = layout.mSize - (mState.mPortrait ? glm::vec2{ 0.0f } : mState.mRemoveCursor);
				}
			});
		}

		void calcPos(auto& ctx, auto& screen, auto& layout, auto& wrapper) {\
			wrapper.forEach([&]<typename cell_t>(cell_t& cell) {
				// NavBar
				if constexpr (cell_t::index == 0) {
					auto& ctlLyt = cell.control().layout();
					ctlLyt.mPos = layout.mPos;
				// Side bar
				} else if constexpr (cell_t::index == 1) {
					auto& ctlLyt = cell.control().layout();
					mState.mSideHovered = ctlLyt.overlaps(mState.mMouseCursor);
					ctlLyt.mPos = layout.mPos + glm::vec2{ 0.0f, mState.mRemoveCursor.y };
					if (mState.mPortrait and not mState.mSideFocus) {
						ctlLyt.mPos.x -= ctlLyt.mSize.x;
					}
				// Main cell
				} else {
					auto& ctlLyt = cell.control().layout();
					mState.mMainHovered = ctlLyt.overlaps(mState.mMouseCursor);
					ctlLyt.mPos = layout.mPos + mState.mRemoveCursor;
					if (mState.mPortrait or mState.mSideFocus) {
						ctlLyt.mPos.x = layout.mPos.x + (mState.mSideFocus ? ctlLyt.mSize.x : 0.0f);
					}
				}
			});
		}

		void on(MouseMotion* event, auto& screen, auto& lyt, auto& wrapper) {
			mState.mMouseCursor = event->mPosition;

			if (mState.mDrag.has_value() and mState.mPortrait) {
				mState.mDrag = mState.mDrag.value() > mState.mMouseCursor.x ? consteval_float{ mState.mMouseCursor.x } : mState.mDrag.value();
				auto dist = mState.mMouseCursor.x - mState.mDrag.value();
				if (dist > drag_distance_for_sidebar) {
					mState.mSideFocus = true;
				}
			} else if (not mState.mPortrait) {
				mState.mSideFocus = false;
			}
		}
		void on(MouseButton* button, auto& screen, auto& lyt, auto& wrapper) {
			if (button->mPressed and not mState.mDrag.has_value()) {
				mState.mDrag.emplace(mState.mMouseCursor.x);
			}
			if (button->mPressed and mState.mSideFocus) {
				mState.mSideFocus = false;
				mState.mDrag.reset();
			}
			if (not button->mPressed) {
				mState.mDrag.reset();
			}
		}

		static inline NavLayoutState mState{};
		static constexpr float drag_distance_for_sidebar = 100.0f;
	};
	static constexpr NavLayoutImpl NavLayout;
}