/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "FileAssetLoader.hxx"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

using namespace sui;

FileAssetLoader::FileAssetLoader(std::filesystem::path chroot) : mRoot(std::move(chroot)) {}

std::vector<uint8_t> FileAssetLoader::load(const std::filesystem::path& path, std::ios::openmode mode) const {
	if (not mBackupLoader) {
		return loadImpl(path, mode).value();
	}
	return loadImpl(path, mode).value_or(mBackupLoader->load(path, mode));
}

std::optional<std::vector<uint8_t>> FileAssetLoader::loadImpl(const std::filesystem::path& path, std::ios::openmode mode) const {
	std::ifstream fileStream{ mRoot.empty() ? path : mRoot / path, mode };
	return std::vector<uint8_t>{ std::istreambuf_iterator{fileStream}, {} };
}

void FileAssetLoader::backupLoader(std::unique_ptr<IAssetLoader>&& loader) {
	mBackupLoader = std::move(loader);
}
