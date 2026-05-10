/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include "TextureLoader.hxx"

#include <bgfx/bgfx.h>

#include <filesystem>
#include <optional>
#include <vector>

namespace sui {
	struct IAssetLoader {
		virtual ~IAssetLoader() = default;

		[[nodiscard]] virtual std::vector<uint8_t> load(const std::filesystem::path& path, std::ios::openmode mode = std::ios::binary) const = 0;
		[[nodiscard]] virtual std::optional<std::vector<uint8_t>> loadImpl(const std::filesystem::path& path, std::ios::openmode mode = std::ios::binary) const = 0;
		[[nodiscard]] virtual bgfx::TextureHandle loadTexture(const std::filesystem::path& path) const {
			return TextureLoader::loadTexture(load(path));
		};
		virtual void backupLoader(std::unique_ptr<IAssetLoader>&& loader) {};
	};
}