/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <draw/units/Drawing.hxx>
#include <draw/units/Image.hxx>
#include <spatial/Layout.hxx>
#include <render/Image.hxx>
#include <util/poof.hxx>

namespace sui {
	enum struct ImageScaleMode {
		Fixed,
		KeepRatio,
		Free
	};

	template<
		glm::vec2 dimensions = glm::vec2{ 5.0f },
		ImageScaleMode scale_mode = ImageScaleMode::Free,
		auto source_fn = [] -> std::shared_ptr<ro::Image> { return nullptr; }
	>
	struct ImageImpl {
		template<glm::vec2 new_dimensions = glm::vec2{ 5.0f }>
		consteval decltype(auto) dims() const {
			return sui::poof<ImageImpl<new_dimensions, scale_mode, source_fn>>();
		}

		template<ImageScaleMode new_scale_mode = ImageScaleMode::Free>
		consteval decltype(auto) scale() const {
			return sui::poof<ImageImpl<dimensions, new_scale_mode, source_fn>>();
		}

		template<auto new_source_fn>
		consteval decltype(auto) source() const {
			return sui::poof<ImageImpl<dimensions, scale_mode, new_source_fn>>();
		}

		void calcLayout(auto& dc, auto& state, Layout& lyt, auto& wrapper) {
			if (not mImage and mSourceTimer <= 0.0f) {
				mImage = source_fn();
				mSourceTimer = 1.0f;
			}
			mSourceTimer -= static_cast<float>(dc.getDeltaTime().count());
			if constexpr (scale_mode == ImageScaleMode::Fixed) {
				lyt.mMinSize = dimensions;
			} else {
				// If ur image is smaller than 5x5 pixels, that's an Icon.
				// I'm being generous.
				lyt.mMinSize = glm::vec2{ 5.0f };
			}


			lyt.setSize(glm::max(lyt.mMinSize, glm::max(lyt.size(), dimensions)));
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
			if (not mImage) {
				return;
			}
			if constexpr (scale_mode == ImageScaleMode::Free) {
				drawing.draw<sdu::Image>(lyt.min(), lyt.max(), mImage->handle());
			} else if constexpr (scale_mode == ImageScaleMode::Fixed) {
				const auto pos = lyt.center() - (dimensions * 0.5f);
				drawing.draw<sdu::Image>(pos, pos + dimensions, mImage->handle());
			} else if constexpr (scale_mode == ImageScaleMode::KeepRatio) {
				//TODO: Impl this
			}
		}

		static inline std::shared_ptr<ro::Image> mImage{};
		static inline float mSourceTimer = 0.0f;
	};
	static constexpr ImageImpl Image;
}