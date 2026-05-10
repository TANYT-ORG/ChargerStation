/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */

#include "SDLAssetLoader.hxx"

#include <SDL3/SDL_iostream.h>
#include <spdlog/sinks/android_sink.h>
#include <spdlog/spdlog.h>
#include <util/assert.hxx>

#include <fstream>
#include <utility>

using namespace sui;

SDLAssetLoader::SDLAssetLoader(std::filesystem::path chroot) : mRoot(std::move(chroot)) {}

std::vector<uint8_t> SDLAssetLoader::load(const std::filesystem::path& path, std::ios::openmode mode) const {
	if (not mBackupLoader) {
		return loadImpl(path, mode).value();
	}
	auto result = loadImpl(path, mode);
	if (not result.has_value()) {
		return mBackupLoader->load(path, mode);
	}
	return result.value();
}

std::optional<std::vector<uint8_t>> SDLAssetLoader::loadImpl(const std::filesystem::path& path, std::ios::openmode mode) const {
	auto fullPath = mRoot / path;
	spdlog::info("Loading '{}'...", fullPath.string());
	// Determine read/write
	std::string s;
	if ((mode & std::ios::in) && (mode & std::ios::out)) s = "r+";
	else if (mode & std::ios::out) s = (mode & std::ios::app) ? "a" : "w";
	else if (mode & std::ios::in) s = "r";
	else s = "r";  // fallback

	// Append '+' if in append+read mode
	if ((mode & std::ios::in) && (mode & std::ios::app)) s = "a+";

	// Append 'b' for binary mode
	if (mode & std::ios::binary) s += 'b';
	auto* rw = SDL_IOFromFile(fullPath.string().c_str(), s.c_str());
	if (not rw) {
        auto error = SDL_GetError();
        spdlog::error("SDL_IOFromFile failed: {}", error);
        return std::nullopt;
    }
	auto size = SDL_SeekIO(rw, 0, SDL_IO_SEEK_END);
    SDL_SeekIO(rw, 0, SDL_IO_SEEK_SET);
    //auto iostat = SDL_GetIOStatus(rw);
	std::vector<uint8_t> data(size);
	if (0 >= SDL_ReadIO(rw, data.data(), data.size())) {
        auto error = SDL_GetError();
        spdlog::error("SDL_ReadIO failed: {}", error);
		SDL_CloseIO(rw);
        return std::nullopt;
    }
	SDL_CloseIO(rw);

	spdlog::info("Loaded '{}'!", fullPath.string());
	return data;
}

void SDLAssetLoader::backupLoader(std::unique_ptr<IAssetLoader>&& loader) {
	mBackupLoader = std::move(loader);
}
