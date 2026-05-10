#pragma once

#include <util/poof.hxx>

#ifdef __EMSCRIPTEN__
#include <emscripten/fetch.h>
#else
#include <cpr/cpr.h>
#endif

#include <spdlog/spdlog.h>

#include <string>
#include <utility>
#include <vector>

namespace sui {
	struct FetchResponse {};

	struct FetchResult {
		[[nodiscard]] constexpr std::string_view text() const {
			if (std::holds_alternative<std::string_view>(mText)) {
				return std::get<std::string_view>(mText);
			}
			/*if (std::holds_alternative<std::string>(mText)) {
				return std::get<std::string>(mText);
			}*/
			return "";
		}

		constexpr FetchResult() = default;
		~FetchResult() = default;

#ifdef __EMSCRIPTEN__
		constexpr explicit FetchResult(emscripten_fetch_t* fetch) : mFetch{fetch} {
			mText = std::string_view{ fetch->data, static_cast<size_t>(fetch->numBytes) };
		}
#else
		explicit FetchResult(cpr::Response response) : mResponse{std::move(response)}, mText{mResponse.text} {}
#endif

#ifdef __EMSCRIPTEN__
		emscripten_fetch_t* mFetch = nullptr;
#else
		cpr::Response mResponse{};
#endif
		std::variant<std::monostate, std::string_view> mText{};
	};

	template<auto success, auto progress, auto error>
	struct FetchRequest {
		constexpr FetchRequest() = default;
		constexpr ~FetchRequest() = default;

		template<auto cb>
		static constexpr auto fetch_result_wrap = [](auto fetch){
			cb(FetchResult{ fetch });
		};

		template<auto cb>
		static constexpr auto fetch_close = [](const auto& result){
			cb(result);
#ifdef __EMSCRIPTEN__
			emscripten_fetch_close(result.mFetch);
#endif
		};

#ifdef __EMSCRIPTEN__
		FetchRequest(const std::string_view uri, const std::string_view method, const std::vector<std::pair<std::string, std::string>>& headers) : mUri{ uri } {
			emscripten_fetch_attr_init(&mAttr);
			strcpy(mAttr.requestMethod, method.data());
			mAttr.attributes = EMSCRIPTEN_FETCH_LOAD_TO_MEMORY;
			mAttr.withCredentials = EM_TRUE;

			for (const auto& [name, value] : headers) {
				if (not name.empty() and not value.empty()) {
					mHeaderValues.emplace_back(name);
					mHeaderValues.emplace_back(value);
				}
			}
			for (const auto& header : mHeaderValues) {
				mHeaderPointers.emplace_back(header.c_str());
			}
			mHeaderPointers.emplace_back(nullptr);
			if (mHeaderPointers.size() > 1) {
				mAttr.requestHeaders = mHeaderPointers.data();
			}

			if constexpr (not std::is_same_v<decltype(success), std::nullopt_t>) {
				mAttr.onsuccess = fetch_result_wrap<fetch_close<success>>;
			}
			if constexpr (not std::is_same_v<decltype(progress), std::nullopt_t>) {
				mAttr.onprogress = fetch_result_wrap<progress>;
			}
			if constexpr (not std::is_same_v<decltype(error), std::nullopt_t>) {
				mAttr.onerror = fetch_result_wrap<fetch_close<error>>;
			}
		}
#else
		FetchRequest(const std::string_view uri, const std::string_view method, const std::vector<std::pair<std::string, std::string>>& headers) : mMethod{method}, mUri{uri}, mHeaders{headers} {}
#endif

		void perform() {
			try {
				spdlog::info("Okay, performing fetch for realz from '{}'...", mUri);
#ifdef __EMSCRIPTEN__
				emscripten_fetch(&mAttr, mUri.c_str());
#else
				cpr::Header headers;
				for (const auto& [name, value] : mHeaders) {
					if (not name.empty() and not value.empty()) {
						headers[name] = value;
					}
				}
				cpr::GetCallback([](const cpr::Response& response) {
					FetchResult fetch_result{ response };
					if (response.status_code == 200) {
						if constexpr (not std::is_same_v<decltype(success), std::nullopt_t>) {
							success(fetch_result);
						}
					} else {
						if constexpr (not std::is_same_v<decltype(error), std::nullopt_t>) {
							error(fetch_result);
						}
					}
				}, cpr::Url{mUri}, headers, cpr::ProgressCallback{[](cpr::cpr_off_t downloadTotal, cpr::cpr_off_t downloadNow, cpr::cpr_off_t uploadTotal, cpr::cpr_off_t uploadNow, intptr_t userdata) -> bool {
					//FetchResult result{ downloadTotal, downloadNow, uploadTotal, uploadNow, userdata };
					//progress();
					if constexpr (not std::is_same_v<decltype(progress), std::nullopt_t>) {
						progress();
					}
					return true;
				}});
#endif
				spdlog::info("Done! Response?");
			} catch (std::exception& e) {
				spdlog::error("Fetch failed: {}", e.what());
			} catch (...) {
				spdlog::error("Fetch failed: Unknown error");
			}
		}

#ifdef __EMSCRIPTEN__
		emscripten_fetch_attr_t mAttr{};
		std::vector<std::string> mHeaderValues{};
		std::vector<const char*> mHeaderPointers{};
#endif
		std::string mMethod{};
		std::string mUri{};
		std::vector<std::pair<std::string, std::string>> mHeaders{};
	};


	template<auto success_cb = std::nullopt, auto progress_cb = std::nullopt, auto error_cb = std::nullopt>
	struct FetchBuilder {
		constexpr FetchBuilder() = default;
		constexpr ~FetchBuilder() = default;
		explicit FetchBuilder(const std::string_view url, const std::string_view method = "GET", std::vector<std::pair<std::string, std::string>> headers = {}) : mUrl{url}, mMethod{method}, mHeaders{std::move(headers)} {}

		[[nodiscard]] decltype(auto) from(const std::string_view url, const std::string_view method = "GET") const {
			return FetchBuilder{ url, method };
		}

		template<auto callback>
		[[nodiscard]] decltype(auto) then() const {
			return FetchBuilder<callback, progress_cb, error_cb>{ mUrl, mMethod, mHeaders };
		}

		template<auto callback>
		[[nodiscard]] decltype(auto) err() const {
			return FetchBuilder<success_cb, progress_cb, callback>{ mUrl, mMethod, mHeaders };
		}

		template<auto callback>
		[[nodiscard]] decltype(auto) poll() const {
			return FetchBuilder<success_cb, callback, error_cb>{ mUrl, mMethod, mHeaders };
		}

		[[nodiscard]] decltype(auto) header(std::string name, std::string value) const {
			auto headers = mHeaders;
			headers.emplace_back(std::move(name), std::move(value));
			return FetchBuilder<success_cb, progress_cb, error_cb>{ mUrl, mMethod, std::move(headers) };
		}

		[[nodiscard]] auto perform() const {
			return FetchRequest<success_cb, progress_cb, error_cb>{ mUrl, mMethod, mHeaders }.perform();
		}

		std::string mUrl{};
		std::string mMethod{};
		std::vector<std::pair<std::string, std::string>> mHeaders{};
	};

	static inline const FetchBuilder<> fetch;
} // namespace sui
