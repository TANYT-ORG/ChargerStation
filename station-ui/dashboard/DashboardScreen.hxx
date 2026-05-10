#pragma once

#include "DashboardApp.hxx"
#include "Dashboard/Common.hxx"
#include "Dashboard/ConfigTab.hxx"
#include "Dashboard/HomePage.hxx"
#include "Dashboard/MediaTab.hxx"
#include "Dashboard/ScheduleTab.hxx"

#include <ui/container/CenterContainer.hxx>
#include <ui/container/MuxContainer.hxx>
#include <ui/container/OptionalContainer.hxx>
#include <ui/container/RootContainer.hxx>
#include <ui/container/SwitchContainer.hxx>
#include <ui/input/Segmented.hxx>
#include <ui/input/Slider.hxx>
#include <ui/pressable/IconButton.hxx>
#include <ui/Screen.hxx>

#ifdef SUI_PLATFORM_WEB
#include <emscripten_browser_file.h>
#endif

#include <algorithm>
#include <array>
#include <chrono>
#include <string_view>

// Shared row used by segmented/tab controls throughout the dashboard.
static constexpr auto NavButtons = Control.mixin(MarginContainer).of(CenterContainer).with<[] {
	return Control.of(ShrinkContainer).with<[] {
		return Control.mixin(MarginContainer.margin<glm::vec4{2.5f}>()).of(HContainer).with<[] {
			return IconLabel<Icons::LAYER, "Home">;
		}>().with<[] {
			return IconLabel<Icons::MUSIC, "Media">;
		}>().with<[] {
			return IconLabel<Icons::CALENDAR, "Schedule">;
		}>().with<[] {
			return IconLabel<Icons::GEAR, "Config">;
		}>();
	}>();
}>();

template<typename member_t = Member>
struct DialogContainerImpl {
	// DialogContainer behaves like a tiny modal manager. Child 0 is the normal page
	// content and child 1 is the pop-up layer that should only receive events while open.
	template<auto member_v, typename new_member_t = Member::var<member_v>>
	[[nodiscard]] consteval decltype(auto) uses() const {
		return sui::poof<DialogContainerImpl<new_member_t>>();
	}

	void on(auto* event, auto& state, auto& lyt, auto& wrapper) {
		// If the dialog is shown
		if (member_t::get(state)) {
			// Forward events to the dialog popup
			wrapper.template usingCell<1>([&] (auto& cell) {
				cell.control().on(event, state);
			});
		} else {
			// Otherwise forward to regular children
			wrapper.template usingCell<0>([&] (auto& cell) {
				cell.control().on(event, state);
			});
		}
	}

	void draw(Drawing& d, auto& state, auto& lyt, auto& wrapper) {
		wrapper.template usingCell<0>([&] (auto& cell) {
			cell.control().draw(d, state);
		});

		// If the dialog is shown
		if (member_t::get(state)) {
			// Draw it on top
			wrapper.template usingCell<1>([&] (auto& cell) {
				cell.control().draw(d, state);
			});
		}
	}
};
static constexpr DialogContainerImpl DialogContainer;

static std::string upload_default_title(std::string_view filename) {
	const size_t slash = filename.find_last_of("/\\");
	const std::string_view leaf = slash == std::string_view::npos ? filename : filename.substr(slash + 1);
	const size_t dot = leaf.find_last_of('.');
	return std::string{ dot == std::string_view::npos ? leaf : leaf.substr(0, dot) };
}

static std::string upload_base64_encode(std::string_view data) {
	static constexpr std::array<char, 64> alphabet{
		'A','B','C','D','E','F','G','H','I','J','K','L','M','N','O','P',
		'Q','R','S','T','U','V','W','X','Y','Z','a','b','c','d','e','f',
		'g','h','i','j','k','l','m','n','o','p','q','r','s','t','u','v',
		'w','x','y','z','0','1','2','3','4','5','6','7','8','9','+','/'
	};

	std::string encoded;
	encoded.reserve(((data.size() + 2) / 3) * 4);

	for (size_t i = 0; i < data.size(); i += 3) {
		const auto a = static_cast<unsigned char>(data[i]);
		const auto b = i + 1 < data.size() ? static_cast<unsigned char>(data[i + 1]) : 0U;
		const auto c = i + 2 < data.size() ? static_cast<unsigned char>(data[i + 2]) : 0U;
		const auto triple = (static_cast<uint32_t>(a) << 16) | (static_cast<uint32_t>(b) << 8) | static_cast<uint32_t>(c);

		encoded.push_back(alphabet[(triple >> 18) & 0x3F]);
		encoded.push_back(alphabet[(triple >> 12) & 0x3F]);
		encoded.push_back(i + 1 < data.size() ? alphabet[(triple >> 6) & 0x3F] : '=');
		encoded.push_back(i + 2 < data.size() ? alphabet[triple & 0x3F] : '=');
	}

	return encoded;
}

static void fail_upload(std::string_view message) {
	gUploadState.mUploadStep = UploadState::Step::FAIL;
	gUploadState.mUploadProg = 0.0f;
	gUploadState.mStatus = "";
	gUploadState.mError = std::string{ message };
}

void handle_upload_file(std::string const& filename, std::string const& mime_type, std::string_view buffer, void*) {
	gUploadState.mFilename = filename;
	gUploadState.mMimeType = mime_type;
	gUploadState.mFileBuffer.assign(buffer.begin(), buffer.end());
	gUploadState.mUploadProg = 0.0f;
	gUploadState.mUploadId = "";
	gUploadState.mError = "";
	gUploadState.mStatus = "Ready to upload";
	if (gUploadState.mTitle.empty()) {
		gUploadState.mTitle = upload_default_title(filename);
	}
	gUploadState.mFileSelected = true;
	spdlog::info("File selected: {} ({} bytes)", filename, buffer.size());
}

static bool begin_upload_transfer() {
	auto& app = reinterpret_cast<DashboardApp&>(App::inst());
	if (not app.mBackendSocket.has_value()) {
		fail_upload("Backend websocket is not connected.");
		return false;
	}

	if (not gUploadState.mFileSelected || gUploadState.mFileBuffer.empty()) {
		fail_upload("Select a file before uploading.");
		return false;
	}

	constexpr size_t chunkSize = 24 * 1024;
	const size_t totalBytes = gUploadState.mFileBuffer.size();
	const size_t totalChunks = std::max<size_t>(1, (totalBytes + chunkSize - 1) / chunkSize);
	const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
	gUploadState.mUploadId = std::to_string(stamp);
	gUploadState.mUploadProg = 0.0f;
	gUploadState.mError = "";
	gUploadState.mStatus = "Starting upload...";
	gUploadState.mUploadStep = UploadState::Step::UPLOAD;

	glz::generic start;
	start["upload_id"] = gUploadState.mUploadId;
	start["filename"] = gUploadState.mFilename;
	start["mime_type"] = gUploadState.mMimeType;
	start["total_bytes"] = totalBytes;
	start["total_chunks"] = totalChunks;
	app.mBackendSocket->send_action<"upload.start">(start);

	for (size_t index = 0; index < totalChunks; ++index) {
		const size_t offset = index * chunkSize;
		const size_t remaining = totalBytes - offset;
		const size_t length = std::min(chunkSize, remaining);

		glz::generic chunk;
		chunk["upload_id"] = gUploadState.mUploadId;
		chunk["index"] = index;
		chunk["total_chunks"] = totalChunks;
		chunk["chunk_b64"] = upload_base64_encode(std::string_view{ gUploadState.mFileBuffer.data() + offset, length });
		app.mBackendSocket->send_action<"upload.chunk">(chunk);

		gUploadState.mUploadProg = static_cast<float>(index + 1) / static_cast<float>(totalChunks);
		gUploadState.mStatus = "Queued chunk " + std::to_string(index + 1) + " / " + std::to_string(totalChunks);
	}

	glz::generic finish;
	finish["upload_id"] = gUploadState.mUploadId;
	app.mBackendSocket->send_action<"upload.finish">(finish);
	gUploadState.mStatus = "Finishing upload...";
	return true;
}

struct UploadDialogControllerImpl {
	void on(WSActionEvent* event, UploadState& state, auto& lyt, auto& wrapper) {
		if (event->mAction == "upload.chunk.ack") {
			const auto& data = event->mData;
			if (data.contains("upload_id") && data["upload_id"].get_string() != state.mUploadId) {
				return;
			}
			if (data.contains("progress")) {
				state.mUploadProg = static_cast<float>(data["progress"].get<double>());
			}
			if (data.contains("received_bytes") && data.contains("total_bytes")) {
				state.mStatus = "Uploaded " + std::to_string(data["received_bytes"].as<uint64_t>()) +
					" / " + std::to_string(data["total_bytes"].as<uint64_t>()) + " bytes";
			}
		} else if (event->mAction == "upload.complete") {
			const auto& data = event->mData;
			if (data.contains("upload_id") && data["upload_id"].get_string() != state.mUploadId) {
				return;
			}
			state.mUploadProg = 1.0f;
			state.mStatus = "Upload complete";
			state.mUploadStep = UploadState::Step::SUCCESS;
			state.mFileBuffer.clear();
		} else if (event->mAction == "upload.failed") {
			const auto& data = event->mData;
			if (data.contains("upload_id") && data["upload_id"].get_string() != state.mUploadId) {
				return;
			}
			fail_upload(data.contains("message") ? data["message"].get_string() : "Upload failed.");
		}

		wrapper.forEach([&](auto& cell) {
			cell.control().on(event, state);
		});
	}
};
static constexpr UploadDialogControllerImpl UploadDialogController;

static constexpr auto DialogColor = Colors::WHITE.lerp(Colors::TRANSPARENT, 0.25f);
static constexpr auto UploadDialog = [] {
	return Control.of(TransformContainer.position<&DashboardState::mPopupPosition>().scale<&DashboardState::mPopupScale>()).with<[] {
		// This whole tree is one modal flow. SwitchContainer picks the active "step"
		// (select file, uploading, success form) from UploadState::mUploadStep.
		return Control.of(CenterContainer).use<&gUploadState>().with<[] {
			return Control.of(CardContainer.color<DialogColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(VContainer).with<Shrink, [] {
						return Control.of(HContainer).with<[] {
							return Control.of(Label.text<"Upload Media">().color<Colors::BLACK>());
						}>().with<[] { return Control.of(Spacer); }>().with<Shrink, [] {
							return Control.of(TextButton.text<"Cancel">().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
								gDashState.mUploadDialog = false;
								gDashState.updateInputLayer();
								gUploadState.reset();
							}>());
						}>();
					}>().with<[] {
						return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
							return Control.of(SwitchContainer.uses<&UploadState::mUploadStep>()).with<[] {
								return Control.of(VContainer).with<[] {
									return Control.of(VContainer).with<Shrink, [] {
										return Control.of(HContainer).with<[] {
											return Control.of(Label.text<"Select file">().color<Colors::BLACK>());
										}>().with<[] {
											return Control.of(TextButton.text<"Select">().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
	#ifdef SUI_PLATFORM_WEB
												spdlog::info("Opening browser file select...");
												emscripten_browser_file::upload(".wav,.mp3,.m4a", handle_upload_file);
	#endif
											}>());
										}>();
									}>().with<Shrink, [] {
										return Control.of(OptionalContainer.uses<&UploadState::mFileSelected>()).with<[] {
											return Control.of(MarginContainer.margin<glm::vec4{ 0.0f, 8.0f, 0.0f, 0.0f }>()).with<[] {
												return Control.of(FormatLabel.format<"Selected: {}">().uses<&UploadState::mFilename>().color<Colors::GRAY>().align_x<AlignmentX::Left>());
											}>();
										}>();
									}>();
								}>().with<Shrink, [] {
									return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
										return Control.of(OptionalContainer.uses<&UploadState::mFileSelected>()).with<[] {
											return Control.of(TextButton.text<"Upload">().color<Colors::ORANGE>().that<[](ButtonPressed* event, UploadState& state, auto& lyt, auto& wrapper) {
												begin_upload_transfer();
											}>());
										}>();
									}>();
								}>();
							}>().with<[] {
								return Control.of(VContainer).with<[] {
									return Control.of(Label.text<"Uploading...">().color<Colors::GRAY>());
								}>().with<Shrink, [] {
									return Control.of(MarginContainer.margin<glm::vec4{ 0.0f, 8.0f, 0.0f, 0.0f }>()).with<[] {
										return Control.of(FormatLabel.format<"{}">().uses<&UploadState::mStatus>().color<Colors::BLACK>().align_x<AlignmentX::Left>());
									}>();
								}>().with<Shrink, [] {
									return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
										return Control.of(Slider.uses<&UploadState::mUploadProg>());
									}>();
								}>();
							}>().with<[] {
								return Control.of(VContainer).with<[] {
									return Control.of(Label.text<"Title">().color<Colors::BLACK>().align_x<AlignmentX::Left>());
								}>().with<[] {
									return Control.of(CardContainer.color<Colors::BLACK.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
										return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
											return Control.of(LineInput.color<Colors::BLACK>().uses<&UploadState::mTitle>());
										}>();
									}>();
								}>().with<[] { return Control.of(Spacer); }>().with<[] {
									return Control.of(Label.text<"Author">().color<Colors::BLACK>().align_x<AlignmentX::Left>());
								}>().with<[] {
									return Control.of(CardContainer.color<Colors::BLACK.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
										return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
											return Control.of(LineInput.color<Colors::BLACK>().uses<&UploadState::mAuthor>());
										}>();
									}>();
								}>().with<[] { return Control.of(Spacer); }>().with<[] {
									return Control.of(Label.text<"Tags (separate with ',')">().color<Colors::BLACK>().align_x<AlignmentX::Left>());
								}>().with<[] {
									return Control.of(CardContainer.color<Colors::BLACK.lerp(Colors::TRANSPARENT, 0.5f)>()).with<[] {
										return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
											return Control.of(LineInput.color<Colors::BLACK>().uses<&UploadState::mTags>());
										}>();
									}>();
								}>().with<[] { return Control.of(Spacer.space<glm::vec4{ 5.0f }>()); }>().with<[] {
									return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
										return Control.of(TextButton.text<"Done">().color<Colors::ORANGE>().that<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
											gDashState.mUploadDialog = false;
											gDashState.updateInputLayer();
											gUploadState.reset();
										}>());
									}>();
								}>().with<[] { return Control.of(Spacer.space<glm::vec4{ 5.0f }>()); }>();
							}>().with<[] {
								return Control.of(VContainer).with<[] {
									return Control.of(Label.text<"Upload failed">().color<Colors::RED>());
								}>().with<Shrink, [] {
									return Control.of(MarginContainer.margin<glm::vec4{ 0.0f, 8.0f, 0.0f, 0.0f }>()).with<[] {
										return Control.of(FormatLabel.format<"{}">().uses<&UploadState::mError>().color<Colors::BLACK>().align_x<AlignmentX::Left>());
									}>();
								}>().with<Shrink, [] {
									return Control.of(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
										return Control.of(TextButton.text<"Back">().that<[](ButtonPressed* event, UploadState& state, auto& lyt, auto& wrapper) {
											state.mUploadStep = UploadState::Step::SELECT;
											state.mError = "";
											state.mStatus = "";
											state.mUploadProg = 0.0f;
										}>());
									}>();
								}>().with<[] { return Control.of(Spacer.space<glm::vec4{ 5.0f }>()); }>();
							}>();
						}>();
					}>();
				}>();
			}>().with<[] { return Control.of(UploadDialogController); }>();
		}>();
	}>();
};

static constexpr auto ConfirmationDialog = [] {
	return Control.of(TransformContainer.position<&DashboardState::mPopupPosition>().scale<&DashboardState::mPopupScale>()).with<[] {
		return Control.of(CenterContainer).use<&gConfirmationState>().with<[] {
			return Control.of(CardContainer.color<DialogColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(VContainer).with<[] {
						return Control.of(MarginContainer.margin<glm::vec4{ 25.0f }>()).with<[] {
							return Control.of(FormatLabel.format<"{}", &ConfirmationStateImpl::mMessage>());
						}>();
					}>().with<Shrink, [] {
						return Control.of(HContainer).mixin(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
							return Control.of(TextButton.text<"Yes">().color<Colors::RED>().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
								if (gConfirmationState.mYesFn) {
									gConfirmationState.mYesFn();
								}
								else {
									gDashState.mConfirmationDialog = false;
									gDashState.updateInputLayer();
								}
							}>>());
						}>().with<[] {
							return Control.of(TextButton.text<"No">().color<Colors::LIGHT_BLUE>().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
								if (gConfirmationState.mNoFn) {
									gConfirmationState.mNoFn();
								} else {
									gDashState.mConfirmationDialog = false;
									gDashState.updateInputLayer();
								}
							}>>());
						}>();
					}>();
				}>();
			}>();
		}>();
	}>();
};

static constexpr auto UserDialog = [] {
	return Control.of(TransformContainer.position<&DashboardState::mPopupPosition>().scale<&DashboardState::mPopupScale>()).with<[] {
		return Control.of(CenterContainer).with<[] {
			return Control.of(CardContainer.color<DialogColor>()).with<[] {
				return Control.of(MinimumContainer.size<glm::vec2{ 360.0f, 240.0f }>()).with<[] {
					return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
						return Control.of(VContainer).with<Shrink, [] {
							return Control.of(HContainer).with<[] {
								return Control.of(Spacer);
							}>().with<Shrink, [] {
								return Control.of(CenterContainer).with<[] {
									return Control.of(TextButton.text<"Close">().that<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
										gDashState.mUserDialog = false;
										gDashState.updateInputLayer();
									}>());
								}>();
							}>();
						}>().with<[] {
							return Control.of(HContainer).with<Shrink, [] {
								return Control.of(Icon.icon<Icons::USER>());
							}>().with<[] {
								return Control.use<&gUserSession>().of(VContainer).cells<Shrink>().with<[] {
									return Control.of(FormatLabel.format<"Username: {}", &UserSession::mUserName>());
								}>().with<[] {
									return Control.of(FormatLabel.format<"Email: {}", &UserSession::mEmail>());
								}>();
							}>();
						}>().with<Shrink, [] {
							return Control.of(HContainer).with<[] {
								return Control.of(Spacer);
								}>().with<Shrink, [] {
									return Control.of(TextButton.text<"Logout">().color<Colors::RED>().that<Binds::fn<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
										auto& app = reinterpret_cast<DashboardApp&>(App::inst());
										app.logout();
									}>>());
								}>();
							}>();
					}>();
				}>();
			}>();
		}>();
	}>();
};

using DashboardScreen = Screen::of<&gDashState>::with<[] {
	// DashboardScreen is the root control tree for the dashboard app.
	// SwitchContainer swaps complete pages based on the selected tab index.
	return Control.of(RootContainer).with<[] {
		return Control.of(MuxContainer.uses<&DashboardState::mInputLayer>()).with<[] {
			return Control.of(BgCtl).with<[] {
				return Control.mixin(MarginContainer.margin<glm::vec4{10.0f}>()).of(VContainer).with<Shrink, [] {
					return Control.of(HContainer).with<[] {
						return Control.of(CenterContainer).with<[] {
							return Control.mixin(MarginContainer.margin<glm::vec4{5.0f}>()).of(Segmented.uses<&DashboardState::mTab>()).with<[] {
								return Control.of(Label.text<"Home">().align<AlignmentX::Center, AlignmentY::Center>());
							}>().with<[] {
								return Control.of(Label.text<"Media">().align<AlignmentX::Center, AlignmentY::Center>());
							}>().with<[] {
								return Control.of(Label.text<"Schedule">().align<AlignmentX::Center, AlignmentY::Center>());
							}>().with<[] {
								return Control.of(Label.text<"Config">().align<AlignmentX::Center, AlignmentY::Center>());
							}>();
						}>();
					}>().with<Shrink, [] {
						return Control.of(IconButton.margin<glm::vec4{ 8.0f, 6.0f, 12.0f, 6.0f }>().color<Colors::LIGHT_BLUE>().icon<Icons::USER>().that<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
							gDashState.mUserDialog = true;
							gDashState.updateInputLayer();
						}>());
					}>();
				}>().with<[] {
					return Control.of(SwitchContainer.uses<&DashboardState::mTab>()).with<[] {
						return HomeTab;
					}>().with<[] {
						return MediaTab;
					}>().with<[] {
						return ScheduleTab;
					}>().with<[] {
						return ConfigTab;
					}>();
				}>();
			}>();
		}>().with<[] {
			return Control.of(OptionalContainer.uses<&DashboardState::mMediaDialog>()).with<MediaDialog>();
		}>().with<[] {
			return Control.of(OptionalContainer.uses<&DashboardState::mUploadDialog>()).with<UploadDialog>();
		}>().with<[] {
			return Control.of(OptionalContainer.uses<&DashboardState::mConfirmationDialog>()).with<ConfirmationDialog>();
		}>().with<[] {
			return Control.of(OptionalContainer.uses<&DashboardState::mUserDialog>()).with<UserDialog>();
		}>();
	}>();
}>;
