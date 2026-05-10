#pragma once

#include <glm/glm.hpp>

namespace sui {
	struct Region {
		[[nodiscard]] constexpr bool overlaps(const glm::vec2 point) const {
			return glm::all(glm::lessThanEqual(min(), point)) && glm::all(glm::greaterThanEqual(max(), point));
		}

		[[nodiscard]] glm::vec2 min() const {
			return mValue;
		}
		[[nodiscard]] glm::vec2 max() const {
			return { mValue.z, mValue.w };
		}

		[[nodiscard]] glm::vec2 pos() const {
			return min();
		}
		[[nodiscard]] glm::vec2 size() const {
			return max() - min();
		}

		[[nodiscard]] float area() const {
			auto sz = size();
			return sz.x * sz.y;
		}

		[[nodiscard]] glm::vec2 center() const {
			// Chef's kiss - mg
			return min() + (size() * 0.5f);
		}

		void setPosX(const float x) {
			const auto sz = size();
			mValue.x = x;
			setSize(sz);
		}
		void setPosY(const float y) {
			const auto sz = size();
			mValue.y = y;
			setSize(sz);
		}
		void setPos(const glm::vec2& pos) {
			const auto sz = size();
			mValue.x = pos.x;
			mValue.y = pos.y;
			setSize(sz);
		}

		void setSizeX(const float x) {
			auto sz = size();
			sz.x = x;
			setSize(sz);
		}
		void setSizeY(const float y) {
			auto sz = size();
			sz.y = y;
			setSize(sz);
		}
		void setSize(const glm::vec2& sz) {
			mValue = {
				min(),
				min() + sz
			};
		}

		void setMin(const glm::vec2& min) {
			mValue.x = min.x;
			mValue.y = min.y;
		}
		void setMax(const glm::vec2& max) {
			mValue.z = max.x;
			mValue.w = max.y;
		}

		Region() = default;
		Region(const glm::vec4& region) {
			mValue = region;
		}
		// ReSharper disable once CppNonExplicitConversionOperator
		operator glm::vec4() const { // NOLINT(*-explicit-constructor)
			return mValue;
		}

		glm::vec4 mValue{};
	};
}