#pragma once

#include "Region.hxx"

#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/component_wise.hpp>
#include <glm/gtx/compatibility.hpp>

namespace sui {
	struct Layout {
		void fix() {
			// Layout math occasionally produces inf/NaN while a widget is being configured.
			// Reset those cases before they can poison later calculations.
			if (not glm::all(glm::isfinite(min()))) {
				mRegion.setMin({});
			}
			if (not glm::all(glm::isfinite(max()))) {
				mRegion.setMax({});
			}
			if (not glm::all(glm::isfinite(mMinSize))) {
				mMinSize = {};
			}
			const auto sz = glm::max(size(), mMinSize);
			mRegion.setSize(sz);
			if (mMaxRegion.has_value()) {
				// Clamp the final region into its parent/container bounds.
				mRegion.setMin(glm::max(mRegion.min(), mMaxRegion->min()));
				mRegion.setMax(glm::min(mRegion.max(), mMaxRegion->max()));
				const auto maxSz = mMaxRegion->size();
				if (maxSz.x < mMinSize.x) {
					//spdlog::warn("maxSz.x ({}) < mMinSize.x ({})", mMaxRegion->size().x, mMinSize.x);
				}
				if (maxSz.y < mMinSize.y) {
					//spdlog::warn("maxSz.y ({}) < mMinSize.y ({})", mMaxRegion->size().y, mMinSize.y);
				}
			}
		}

		[[nodiscard]] glm::vec2 center() const {
			// Common helper for alignment code that needs the midpoint of the rectangle.
			return min() + (size() * 0.5f);
		}

		[[nodiscard]] glm::vec2 min() const {
			return mRegion.min();
		}
		[[nodiscard]] glm::vec2 max() const {
			return mRegion.max();
		}

		[[nodiscard]] glm::vec2 pos() const {
			return mRegion.pos();
		}
		[[nodiscard]] glm::vec2 size() const {
			return mRegion.size();
		}
		[[nodiscard]] glm::vec2 minSize() const {
			return mMinSize;
		}

		auto& region() {
			return mRegion;
		}
		[[nodiscard]] auto& region() const {
			return mRegion;
		}
		auto& maxRegion() {
			return mMaxRegion;
		}
		[[nodiscard]] auto& maxRegion() const {
			return mMaxRegion;
		}

		// A "free" layout may grow however it wants. A confined layout must stay inside mMaxRegion.
		[[nodiscard]] bool isFree() const {
			return not isConfined();
		}
		[[nodiscard]] bool isConfined() const {
			return mMaxRegion.has_value();
		}
		// If the layout is not free, it is confined. This gives you the region it is confined to.
		Region& confinement() {
			return mMaxRegion.value();
		}
		[[nodiscard]] const Region& confinement() const {
			return mMaxRegion.value();
		}

		void setPosX(const float x) {
			mRegion.setPosX(x);
		}
		void setPosY(const float y) {
			mRegion.setPosY(y);
		}
		void setPos(const glm::vec2& pos) {
			mRegion.setPos(pos);
		}

		void setSizeX(const float x) {
			mRegion.setSizeX(x);
		}
		void setSizeY(const float y) {
			mRegion.setSizeY(y);
		}
		void setSize(const glm::vec2& sz) {
			mRegion.setSize(sz);
		}
		void setMinSize(const glm::vec2& sz) {
			mMinSize = sz;
		}

		void setMin(const glm::vec2& min) {
			mRegion.setMin(min);
		}
		void setMax(const glm::vec2& max) {
			mRegion.setMax(max);
		}

		void setRegion(const Region& region) {
			mRegion = region;
		}

		[[nodiscard]] decltype(auto) maxSize() const {
			return mMaxRegion.transform([](const Region& r) {
				return r.size();
			});
		}
		void setMaxRegion(const Region& region) {
			mMaxRegion = region;
		}
		void setMaxSize(const glm::vec2& sz) {
			if (not mMaxRegion) {
				mMaxRegion.emplace();
			}
			mMaxRegion->setSize(sz);
		}
		void resetMaxRegion() {
			mMaxRegion.reset();
		}

		[[nodiscard]] constexpr bool overlaps(const glm::vec2& point) const {
			return mRegion.overlaps(point);
		}
		[[nodiscard]] constexpr bool overlaps(const Region& region) const {
			return mRegion.overlaps(region.min()) || mRegion.overlaps(region.max()) || region.overlaps(mRegion.min()) || region.overlaps(mRegion.max());
		}
		[[nodiscard]] constexpr bool overlaps(const Layout& lyt) const {
			return overlaps(lyt.region());
		}

		glm::vec2 mMinSize{};
		Region mRegion{};
		std::optional<Region> mMaxRegion{};
	};
}
