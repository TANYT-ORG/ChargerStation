/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include "Image.hxx"

#include <ui/Control.hxx>
#include <util/fixed_string.hxx>
#include <web/Fetch.hxx>

#include <spdlog/spdlog.h>

namespace sui {
	template<
		glm::vec2 dimensions = glm::vec2{ 5.0f },
		ImageScaleMode scale_mode = ImageScaleMode::Free,
		fixed_string source_url = ""
	>
	static constexpr auto WebImageImpl = Control.of(Image.dims<dimensions>().template scale<scale_mode>().template source<[] -> std::shared_ptr<ro::Image> {
		static std::shared_ptr<ro::Image> gImage = nullptr;
		static std::mutex gMutex;
		if (gImage != nullptr) {
			std::unique_lock lock{ gMutex };
			return gImage;
		}
		static constexpr auto then = [](const auto& result) {
			std::unique_lock lock{ gMutex };
			if (gImage == nullptr)
				gImage = std::make_shared<ro::Image>(result.text());
		};
		static constexpr auto fail = [](const auto& result) {
			spdlog::error("Error downloading image from {}", source_url.to_view());
		};
		fetch.from(source_url, "GET").template then<then>().template err<[](const auto& result) {
			spdlog::error("Error downloading image from {}", source_url.to_view());

			fetch.from("https://corsproxy.io/?url=" + source_url.str(), "GET").template then<then>().template err<fail>().perform();
		}>().perform();
		std::unique_lock lock{ gMutex };
		return gImage;
	}>());

	template<
		glm::vec2 dimensions = glm::vec2{ 5.0f },
		ImageScaleMode scale_mode = ImageScaleMode::Free,
		fixed_string source_url = ""
	>
	struct WebImageBuilder {
		template<glm::vec2 new_dimensions>
		consteval decltype(auto) dims() const {
			return sui::poof<WebImageBuilder<new_dimensions, scale_mode, source_url>>();
		}
		template<ImageScaleMode new_scale_mode>
		consteval decltype(auto) scale() const {
			return sui::poof<WebImageBuilder<dimensions, new_scale_mode, source_url>>();
		}
		template<fixed_string new_source_url>
		consteval decltype(auto) source() const {
			return sui::poof<WebImageBuilder<dimensions, scale_mode, new_source_url>>();
		}

		[[nodiscard]] consteval decltype(auto) build() const {
			return WebImageImpl<dimensions, scale_mode, source_url>;
		}
	};
	static constexpr WebImageBuilder<> WebImage;
}