/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#pragma once

#include <assets/IAssetLoader.hxx>

namespace sui {
	struct SDLAssetLoader : public IAssetLoader {
		SDLAssetLoader() = default;
		explicit SDLAssetLoader(std::filesystem::path chroot);
		~SDLAssetLoader() override = default;

		std::vector<uint8_t> load(const std::filesystem::path& path, std::ios::openmode mode) const override;
		[[nodiscard]] std::optional<std::vector<uint8_t>> loadImpl(const std::filesystem::path& path, std::ios::openmode mode) const override;

		void backupLoader(std::unique_ptr<IAssetLoader>&& loader) override;
	private:
		std::filesystem::path mRoot;
		std::unique_ptr<IAssetLoader> mBackupLoader;
	};
}