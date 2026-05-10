#pragma once

#include "Common.hxx"

#include <draw/units/TextSize.hxx>
#include <ui/common/Spacer.hxx>
#include <ui/container/CardContainer.hxx>
#include <ui/container/MinimumContainer.hxx>
#include <ui/container/ScrollContainer.hxx>
#include <ui/container/TransformContainer.hxx>
#include <ui/container/VContainer.hxx>
#include <ui/input/LineInput.hxx>
#include <ui/Bind.hxx>
#include <ui/Screen.hxx>
#include <util/string_like.hxx>
#include <web/Fetch.hxx>

#include <glaze/glaze.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <ranges>
#include <string>

using namespace sdu;

// Simple data model used by the HTTP/JSON fetch code below.
struct Song {
	std::string title;
	std::string artist;
	std::optional<std::string> album;
	uint64_t duration = 0;
	uint64_t songid = 0;
	std::optional<uint64_t> year;
};

struct Songs {
	std::vector<Song> songs;
};

// State local to the media browser tab.
struct MediaState {
	std::string mQueryText;
	float mScroll = 0.0f;

	// Songs list
	static inline std::vector<Song> mSongs;
#ifndef SUI_PLATFORM_WEB // Needed bc websockets on diff thread
	static inline std::shared_mutex mSongsLock{};
#endif

	static void search(auto* ws, std::string_view query) {
#ifndef SUI_PLATFORM_WEB
		std::unique_lock lock{ mSongsLock };
#endif
		mSongs.resize(0);
		glz::generic json;
		json["query"] = query;
		ws->template send_action<"search.query">(json);
	}
};
static inline MediaState gMediaState{};

struct MediaDialogState {
	std::string mSongTitle;
	std::string mSongArtist;
	std::string mSongTags{};

	void open(const Song& song) {
		mSongTitle = song.title;
		mSongArtist = song.artist;
		gDashState.mMediaDialog = true;
		gDashState.updateInputLayer();
	}
};
static inline MediaDialogState gMediaDialogState{};

struct SongTitleContainerImpl {
	void draw(Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
		const auto now = static_cast<float>(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::high_resolution_clock::now().time_since_epoch()).count()) / static_cast<float>(1 * 1000 * 1000);

		// Get the text layout from the child's cell
		auto textLyt = wrapper.template usingCell<0>([](auto& cell) {
			return cell.layout();
		});

		auto w = textLyt.minSize().x * 1.5f;

		// If the text width is more than the width available, we need a mask
		if (textLyt.minSize().x > lyt.size().x) {
			auto mask = drawing.derive();
			auto text = drawing.derive();

			// Draw the mask
			mask.draw<Rect>(lyt.min(), lyt.max(), Colors::WHITE);

			// Draw the text
			//auto v = sin(t * 0.1f * 0.3f);
			auto v = fmodf(now * 100.0f, w);
			auto x = v * -1.0;
			Transform transform;
			transform = transform.translate(glm::vec3{ x, 0.0f, 0.0f });
			text.pushTransform(transform);
			wrapper.forEach([&] (auto& cell) {
				cell.control().draw(text, state);
			});
			text.popTransform();

			transform = transform.translate(glm::vec3{ w, 0.0f, 0.0f });
			text.pushTransform(transform);
			wrapper.forEach([&] (auto& cell) {
				cell.control().draw(text, state);
			});
			text.popTransform();

			// Draw to the drawing
			drawing.draw<Drawing>(text, Colors::WHITE, mask);
		} else {
			// Otherwise just draw normally
			wrapper.forEach([&] (auto& cell) {
				cell.control().draw(drawing, state);
			});
		}
	}
};
static constexpr SongTitleContainerImpl SongTitleContainer{};

/* Gets the song list */
template<typename filter_t = Member>
struct MediaResultsImpl {
	template<auto var_v, typename new_member_t = Member::var<var_v>>
	[[nodiscard]] consteval decltype(auto) uses() const {
		static_assert(StringLike<std::decay_t<typename new_member_t::value_type>>, "Member type is not a string-like member type!");
		return sui::poof<MediaResultsImpl<new_member_t>>();
	}

	float boxWidth  = 300.0f;
	float boxHeight = 300.0f;

	float spacingX = 80.0f;
	float spacingY = 50.0f;

	[[nodiscard]] float availableLeft(const Layout& layout) const {
		return layout.pos().x;
	}

	[[nodiscard]] float availableWidth(const Layout& layout) const {
		return layout.size().x;
	}

	[[nodiscard]] int columnCount(const Layout& layout) const {
		const float width = availableWidth(layout);
		const float slotWidth = boxWidth + spacingX;
		return std::max(1, static_cast<int>((width + spacingX) / slotWidth));
	}

	/* Calculates size */
	void calcLayout(auto& drawing, auto& state, auto& layout, auto& wrapper) {
		const int count = static_cast<int>(MediaState::mSongs.size());
		const int cols = columnCount(layout);
		const int rows = std::max(1, (count + cols - 1) / cols);

		float totalHeight = rows * boxHeight + std::max(0, rows - 1) * spacingY + 40.0f;

		layout.mMinSize = glm::vec2{ boxWidth, totalHeight };
		layout.setSizeY(totalHeight);
	}

	void on(WSConnectedEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		auto* ws = event->mWS;
		MediaState::search(ws, ""); // Empty query = all songs
	}

	void on(WSActionEvent* event, auto& state, Layout& lyt, auto& wrapper) {
		if (event->mAction == "search.result") {
			auto data = event->mData;
			Song song;
			if (data.contains("title")) {
				song.title = data["title"].get_string();
			}
			if (data.contains("artist")) {
				song.artist = data["artist"].get_string();
			}
#ifndef SUI_PLATFORM_WEB
			// Lock the songs vec unique so only this thread is using it
			std::unique_lock lock(MediaState::mSongsLock);
#endif
			MediaState::mSongs.emplace_back(song);
			spdlog::info("RECEIVED: {}", data.dump().value_or("Error"));
		}
	}

	void draw(Drawing& drawing, auto& state, auto& layout, auto& wrapper) {
		if (mFirst) {
			// On the first frame, update the search query
			auto& app = reinterpret_cast<DashboardApp&>(App::inst());
			if (app.mBackendSocket.has_value()) {
				MediaState::search(&app.mBackendSocket.value(), "");
				mFirst = false;
			}
		}

		const int cols = columnCount(layout);
		const int count = static_cast<int>(MediaState::mSongs.size());
		int index = 0;

		const float startY = layout.pos().y;
		const float left = availableLeft(layout);
		const float width = availableWidth(layout);

#ifndef SUI_PLATFORM_WEB
		// Lock the songs vec shared so any thread can read
		std::shared_lock lock(MediaState::mSongsLock);
#endif

		auto visible = (layout.mMinSize.y * gMediaState.mScroll) - boxHeight;

		for (auto& song : MediaState::mSongs) {
			auto entry = Control.of(CardContainer.color<CardColor.lerp(Colors::WHITE, 0.25f)>()).with<[] {
				return Control.of(VContainer).with<[] {
					return Control.of(CenterContainer).with<[] {
						return Control.of(Icon.icon<Icons::MUSIC>());
					}>();
				}>().template with<[] {
					return Control.of(SongTitleContainer).with<[] {
						return Control.of(FormatLabel.format<"{} - {}", &Song::title, &Song::artist>());
					}>();
				}>();
			}>();

			const int row = index / cols;
			const int col = index % cols;
			const int rowCount = std::min(cols, count - (row * cols));
			const float rowWidth = rowCount * boxWidth + std::max(0, rowCount - 1) * spacingX;
			const float rowStartX = left + std::max(0.0f, (width - rowWidth) * 0.5f);

			index++;

			glm::vec2 pos{rowStartX + col * (boxWidth + spacingX), startY + row * (boxHeight + spacingY)};
			// Simple optimization - if it isn't visible, don't draw it!
			if (pos.y + boxHeight < visible - boxHeight or pos.y > visible + drawing.getSafeRegion().size().y + boxHeight) {
				// We add boxHeight to ensure the ones on the top edge and bottom edge still get drawn
				continue;
			}

			auto& entryLyt = entry.layout();
			entryLyt.setPos(pos);
			entryLyt.setSizeX(boxWidth);
			entryLyt.setSizeY(boxHeight);
			entryLyt.resetMaxRegion();
			entry.calcLayout(drawing, song);
			entry.draw(drawing, song);

			if (entryLyt.overlaps(mMousePos)) {
				drawing.draw<sdu::Rect>(entryLyt.min(), entryLyt.max(), Colors::TRANSPARENT.lerp(Colors::WHITE, 0.25f));
			}

			if (mClickPos.has_value() and entryLyt.overlaps(mClickPos.value())) {
				mClickPos.reset();

				gMediaDialogState.open(song);
			}
		}
	}

	void on(MouseMotion* event, auto& state, auto& lyt, auto& wrapper) {
		mMousePos = event->mPosition;
	}

	void on(MouseButton* event, auto& state, auto& lyt, auto& wrapper) {
		if (event->mPressed)
			mClickPos = event->mPosition;
	}

	std::optional<glm::vec2> mClickPos{};
	glm::vec2 mMousePos{};
	static inline bool mFirst = true;

	/*
	static inline std::vector<Song> mSongs{ {
		{ "Bohemian Rhapsody", "Queen" },
		{ "Stairway to Heaven", "Led Zeppelin" },
		{ "Hotel California", "Eagles" },
		{ "Smells Like Teen Spirit", "Nirvana" },
		{ "Imagine", "John Lennon" },
		{ "Billie Jean", "Michael Jackson" },
		{ "Like a Rolling Stone", "Bob Dylan" },
		{ "Hey Jude", "The Beatles" },
		{ "Sweet Child O' Mine", "Guns N' Roses" },
		{ "Lose Yourself", "Eminem" },
		{ "Rolling in the Deep", "Adele" },
		{ "Uptown Funk", "Mark Ronson ft. Bruno Mars" },
		{ "Shape of You", "Ed Sheeran" },
		{ "Blinding Lights", "The Weeknd" },
		{ "Take On Me", "a-ha" },
		{ "Africa", "Toto" },
		{ "Wonderwall", "Oasis" },
		{ "Mr. Brightside", "The Killers" },
		{ "Clocks", "Coldplay" },
		{ "Viva La Vida", "Coldplay" },
		{ "Seven Nation Army", "The White Stripes" },
		{ "Creep", "Radiohead" },
		{ "Numb", "Linkin Park" },
		{ "In the End", "Linkin Park" },
		{ "Chandelier", "Sia" },
		{ "Bad Guy", "Billie Eilish" },
		{ "Get Lucky", "Daft Punk" },
		{ "One More Time", "Daft Punk" },
		{ "Take Me to Church", "Hozier" },
		{ "Somebody That I Used to Know", "Gotye" },
		{ "Poker Face", "Lady Gaga" },
		{ "Shake It Off", "Taylor Swift" },
		{ "Blank Space", "Taylor Swift" },
		{ "HUMBLE.", "Kendrick Lamar" },
		{ "Alright", "Kendrick Lamar" },
		{ "SICKO MODE", "Travis Scott" },
		{ "God's Plan", "Drake" },
		{ "Radioactive", "Imagine Dragons" },
		{ "Demons", "Imagine Dragons" },
		{ "Boulevard of Broken Dreams", "Green Day" },
		{ "American Idiot", "Green Day" },
		{ "I Gotta Feeling", "The Black Eyed Peas" },
		{ "Titanium", "David Guetta ft. Sia" },
		{ "Firework", "Katy Perry" },
		{ "Counting Stars", "OneRepublic" },
		{ "Let It Go", "Idina Menzel" },
		{ "Hallelujah", "Leonard Cohen" },
		{ "Take Five", "The Dave Brubeck Quartet" },
		{ "Dream On", "Aerosmith" },
		{ "Enter Sandman", "Metallica" },
		{ "Back in Black", "AC/DC" },
		{ "Thunderstruck", "AC/DC" },
		{ "Paint It Black", "The Rolling Stones" },
		{ "Don't Stop Believin'", "Journey" },
		{ "Eye of the Tiger", "Survivor" },
		{ "Livin' on a Prayer", "Bon Jovi" },
		{ "Stayin' Alive", "Bee Gees" },
		{ "I Will Survive", "Gloria Gaynor" },
		{ "All Star", "Smash Mouth" },
		{ "Smooth Criminal", "Michael Jackson" },
		{ "Watermelon Sugar", "Harry Styles" },
		{ "Drivers License", "Olivia Rodrigo" },
		{ "Take Me Out", "Franz Ferdinand" },
		{ "No Surprises", "Radiohead" },
		{ "Feel Good Inc.", "Gorillaz" },
		{ "Bad Romance", "Lady Gaga" },
		{ "Zombie", "The Cranberries" },
		{ "The Scientist", "Coldplay" },
		{ "Karma Police", "Radiohead" },
		{ "Time", "Pink Floyd" },
		{ "Comfortably Numb", "Pink Floyd" },
		{ "Runaway", "Kanye West" },
		{ "Fix You", "Coldplay" },
		{ "Take On Me", "a-ha" },
		{ "My Hero", "Foo Fighters" },
		{ "Everlong", "Foo Fighters" },
		{ "Shallow", "Lady Gaga & Bradley Cooper" },
		{ "Believer", "Imagine Dragons" },
		{ "Can't Feel My Face", "The Weeknd" },
		{ "A Sky Full of Stars", "Coldplay" },
		{ "Counting Stars", "OneRepublic" },
	} };
	*/
};
static constexpr MediaResultsImpl<> MediaResults;

static constexpr auto MediaExplorer = Control.use<&gMediaState>().of(ScrollContainer.uses<&MediaState::mScroll>()).with<[] {
	return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
		return Control.of(MediaResults.uses<&MediaState::mQueryText>());
	}>();
}>();

static constexpr auto MediaTab = Control.use<&gMediaState>().of(MarginContainer.margin<glm::vec4{10.0f}>()).with<[] {
	return Control.of(VContainer).with<Shrink, [] {
		return Control.of(HContainer).with<[] {
			return Control.of(CardContainer.color<CardColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(HContainer).with<Shrink, [] {
						return Control.of(Icon.icon<Icons::SEARCH>());
					}>().with<Shrink, [] {
						return Control.of(Spacer.space<glm::vec2{ 10.0f }>());
					}>().with<[] {
						return Control.of(MinimumContainer.size<glm::vec2{ 100.0f, 12.0f }>()).with<[] {
							return Control.of(LineInput.size<20.0f>().uses<&MediaState::mQueryText>().that<Binds::fn<[] (LineChanged* event, auto& state, auto& lyt, auto& wrapper) {
								auto& app = reinterpret_cast<DashboardApp&>(App::inst());
								if (app.mBackendSocket.has_value()) {
									MediaState::search(&app.mBackendSocket.value(), event->mText);
								}
							}>>());
						}>();
					}>();
				}>();
			}>();
		}>().with<Shrink, [] {
			return Control.of(HContainer).with<[] {
				return Control.of(Spacer);
			}>().with<Shrink, [] {
				return Control.of(TextButton.text<"+ Upload">().that<Binds::fn<[](ButtonPressed* event, auto& state, auto& lyt, auto& wrapper){
					gDashState.mUploadDialog = true;
					gDashState.updateInputLayer();
				}>>());
			}>();
		}>();
	}>().with<Shrink, [] {
		return Control.of(Spacer.space<glm::vec2{10.0f}>());
	}>().with<[] {
		return Control.of(CardContainer.color<CardColor>()).with<[] {
			return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
				//return Control.of(MediaResults.uses<&MediaState::mQueryText>());
				return Control.of(MediaExplorer);
			}>();
		}>();
	}>();
}>();

static constexpr auto MediaDialog = [] {
	return Control.of(TransformContainer.position<&DashboardState::mPopupPosition>().scale<&DashboardState::mPopupScale>()).with<[] {
		return Control.use<&gMediaDialogState>().of(CenterContainer).with<[] {
			return Control.of(CardContainer.color<CardColor>()).with<[] {
				return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
					return Control.of(HContainer).with<[] {
						return Control.of(VContainer).with<Shrink, [] {
							return Control.of(VContainer).mixin(MarginContainer.margin<glm::vec4{ 5.0f }>()).with<[] {
								return Control.of(FormatLabel.format<"{}", &MediaDialogState::mSongTitle>().text_size<24.0f>().align_x<AlignmentX::Left>());
							}>().with<[] {
								return Control.of(FormatLabel.format<"{}", &MediaDialogState::mSongArtist>().text_size<16.0f>().align_x<AlignmentX::Left>());
							}>();
						}>().with<[] { return Control.of(Spacer); }>().with<[] {
							return Control.of(VContainer).cells<Shrink>().with<[] {
								return Control.of(Label.text<"Tags">().align_x<AlignmentX::Left>());
							}>().with<[] {
								return Control.of(CardContainer.color<CardColor>()).with<[] {
									return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
										return Control.of(LineInput.uses<&MediaDialogState::mSongTags>());
									}>();
								}>();
							}>();
						}>().with<[] { return Control.of(Spacer); }>().with<[] {
							return Control.of(HContainer).with<[] {
								return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
									return Control.of(TextButton.text<"Delete song">().color<Colors::RED>().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
										gConfirmationState.askYN("Are you sure you want to delete this song?", [] {
											//TODO: Delete it
										}, [] {
											gConfirmationState.closeDialog();
										});
									}>>());
								}>();
							}>().with<[] { return Control.of(Spacer); }>().with<[] {
								return Control.of(MarginContainer.margin<glm::vec4{ 10.0f }>()).with<[] {
									return Control.of(TextButton.text<"Close">().that<Binds::fn<[] (ButtonPressed* event, auto& state, auto& lyt, auto& wrapper) {
										gDashState.mMediaDialog = false;
										gDashState.updateInputLayer();
									}>>());
								}>();
							}>();
						}>();
					}>();
				}>();
			}>();
		}>();
	}>();
};
