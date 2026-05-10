/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <spatial/Layout.hxx>
#include <App.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/Rect.hxx>
#include <draw/units/Text.hxx>
#include <draw/units/TextSize.hxx>
#include <input/KeyAction.hxx>
#include <input/MouseInput.hxx>
#include <input/TextAction.hxx>
#include <ui/Bind.hxx>
#include <util/poof.hxx>
#include <util/string_like.hxx>

#include <SDL3/SDL_keycode.h>

#include <optional>
#include <ranges>

namespace sui {
	struct LineChanged {
		std::string_view mText{};
		std::string mOldText{};
	};

	struct LineSubmitted {
		std::string_view mText{};
	};

	struct LineInputStorage {
		static inline std::set<void*> mLineInputs;
	};

	// A control to handle inputting a line of text
	template<
		consteval_float font_size_v = 16.0f,
		Color color_v = Colors::WHITE,
		typename member_t = Member,
		typename bind_t = Bind
	>
	struct LineInputImpl {
		using member_type = member_t;
		using bind_type = bind_t;

		template<consteval_float new_font_size_v>
		consteval decltype(auto) size() const {
			return sui::poof<LineInputImpl<new_font_size_v, color_v, member_type, bind_type>>();
		}
		template<Color new_color_v>
		consteval decltype(auto) color() const {
			return sui::poof<LineInputImpl<font_size_v, new_color_v, member_type, bind_type>>();
		}
		template<auto var_v, typename new_member_t = Member::var<var_v>>
		consteval decltype(auto) uses() const {
			static_assert(StringLike<std::decay_t<typename new_member_t::value_type>>, "Member type is not a string-like member type!");
			return sui::poof<LineInputImpl<font_size_v, color_v, new_member_t, bind_type>>();
		}
		template<typename new_bind_t>
		consteval decltype(auto) that() const {
			return sui::poof<LineInputImpl<font_size_v, color_v, member_type, new_bind_t>>();
		}
		template<auto new_bind_v>
		consteval decltype(auto) that() const {
			return sui::poof<LineInputImpl<font_size_v, color_v, member_type, typename Bind::template fn<new_bind_v>>>();
		}

		constexpr decltype(auto) viewLine(auto& state) const {
			return member_type::get(state);
		}

		void init() {
			LineInputStorage::mLineInputs.emplace(this);
		}

		void update(const Layout& lyt) {
			const auto& surface = App::inst().getMainWindow();
			if (mEditing and not mWasEditing) {
				surface.startTextInput(lyt.mRegion);
			} else if (mEditing) {
				surface.updateTextInputRegion(lyt.mRegion);
			} else if (mWasEditing) {
				surface.stopTextInput();
			}

			mWasEditing = mEditing;
		}

		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
			auto line = viewLine(state);
			if (line.empty()) {
				line = "MIN";
			}
			lyt.mMinSize = drawing.calc<sdu::TextSize>(line, font_size_v);
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
			update(lyt);
			mTabY = lyt.pos().y;
			auto line = viewLine(state);
			drawing.draw<sdu::Text>(lyt.pos(), line, font_size_v, color_v);
			if (not mEditing) {
				return;
			}

			if (mCursor > line.size()) {
				mCursor = line.size();
			}
			auto pre = line.substr(0, mCursor);
			//auto post = line.substr(mCursor);

			static constexpr auto CURSOR_COL = Colors::LIGHT_BLUE;

			if (mSelecting) {
				auto min = glm::min(mCursor, mSelection);
				const auto max = glm::max(mCursor, mSelection);
				auto preSel = line.substr(0, min);
				auto selection = line.substr(min, max - min);

				static constexpr auto SELECT_COL = CURSOR_COL.lerp(Colors::TRANSPARENT, 0.25f);

				auto off = drawing.calc<sdu::TextSize>(preSel, font_size_v);
				auto sz = drawing.calc<sdu::TextSize>(selection, font_size_v);
				auto selectStart = lyt.pos() + glm::vec2{ off.x, 0.0f };
				auto selectEnd = selectStart + sz;
				drawing.draw<sdu::Rect>(selectStart, selectEnd, SELECT_COL);
			}

			auto preSz = drawing.calc<sdu::TextSize>(pre, font_size_v);
			preSz.y = glm::max(preSz.y, font_size_v);
			const auto cursorMin = lyt.pos() + glm::vec2{ preSz.x + mCursorOffset, 0.0f };
			const auto cursorMax = lyt.pos() + glm::vec2{ preSz.x + mCursorOffset + mCursorWidth, preSz.y };

			const float blend = 1.0f - std::pow(0.5f, drawing.getDeltaTime().count() * 36.0f);
			mCursorMin = glm::lerp(mCursorMin, cursorMin, blend);
			mCursorMax = glm::lerp(mCursorMax, cursorMax, blend);

			drawing.draw<sdu::Rect>(mCursorMin, mCursorMax, CURSOR_COL);
		}

		template<typename event_t>
		void preEventHook(event_t* event, auto& state, Layout& layout, auto& wrapper) {}

		template<typename event_t, typename layout_t = Layout>
		void on(event_t* event, auto& state, layout_t& layout, auto& wrapper) {
			preEventHook(event, state, layout, wrapper);

			using state_t = std::decay_t<decltype(state)>;
			using wrapper_t = std::decay_t<decltype(wrapper)>;
			using binder = bind_type::template binder<event_t, state_t, layout_t, wrapper_t>;
			// If our handler is void then we don't want to handle the event
			if constexpr (!std::is_same_v<binder, std::nullptr_t>) {
				binder::on(event, state, layout, wrapper);
			}
		}

		void preEventHook(MouseButton* event, auto& state, Layout& lyt, auto& wrapper) {
			mEditing = lyt.overlaps(event->mPosition);
		}

		void preEventHook(TextAction* event, auto& state, Layout& lyt, auto& wrapper) {
			if (not mEditing) {
				return;
			}

			auto text = member_type::get(state);
			LineChanged changed{
				text, text
			};
			// If text is backspace
			if (event->mText == "\b") {
				if (static_cast<int>(mCursor) - 1 >= 0) {
					if (mSelecting) {
						auto min = glm::min(mCursor, mSelection);
						const auto max = glm::max(mCursor, mSelection);

						text.erase(min, max - min);

						mCursor = min;
						mSelecting = false;
					} else {
						text.erase(--mCursor, 1);
					}
					changed.mText = text;
					member_type::set(state, text);
					on(&changed, state, lyt, wrapper);
				}
				mCursorOffset = -4.0f;
			} else {
				if (mSelecting) {
					auto min = glm::min(mCursor, mSelection);
					const auto max = glm::max(mCursor, mSelection);
					text.erase(min, max - min);
					mCursor = min;

					mSelecting = false;
				}

				text.insert(mCursor, event->mText);
				changed.mText = text;
				member_type::set(state, text);
				on(&changed, state, lyt, wrapper);
				mCursor += event->mText.length();
				mCursorOffset = 4.0f;
			}
		}

		void preEventHook(KeyAction* event, auto& state, Layout& lyt, auto& wrapper) {
			if (not event->mDown) {
				mCursorOffset = 0.0f;
				return;
			}

			const bool wantSelect = (event->mMod & SDL_KMOD_SHIFT) != 0;

			if (event->mKey == SDLK_TAB and mEditing and mWasEditing) {
				std::optional<float> selfY;
				void* closest = nullptr;
				for (auto* input : LineInputStorage::mLineInputs) {
					if (this == input) {
						selfY.emplace(lyt.pos().y);
						continue;
					}

					if (not selfY.has_value())
						continue;

					if (static_cast<LineInputImpl*>(input)->mTabY < selfY.value()) {
						continue;
					}

					if (closest != nullptr) {
						auto distInput = static_cast<LineInputImpl*>(input)->mTabY - selfY.value();
						auto distClosest = static_cast<LineInputImpl*>(closest)->mTabY - selfY.value();

						if (distInput < distClosest) {
							closest = input;
						}
						continue;
					}
					closest = input;
				}
				if (closest) {
					static_cast<LineInputImpl*>(closest)->mEditing = true;
					mEditing = false;
					return;
				}
			}

			if (event->mKey == SDLK_LEFT) {
				if (wantSelect) {
					mSelection = mSelecting ? mSelection : mCursor;
				}
				if (mCursor > 0)
					mCursor--;

				if (not wantSelect) {
					mSelecting = false;
				}
			} else if (event->mKey == SDLK_RIGHT) {
				if (wantSelect) {
					mSelection = mSelecting ? mSelection : mCursor;
				}
				mCursor++;

				if (not wantSelect) {
					mSelecting = false;
				}
			}
		}

		bool mEditing = false;
		bool mWasEditing = false;
		uint32_t mCursor = 0;
		uint32_t mSelection = 0;
		bool mSelecting = false;
		float mCursorOffset = 0.0f;
		float mCursorWidth = 2.5f;
		glm::vec2 mCursorMin{};
		glm::vec2 mCursorMax{};
		float mTabY = 0.0f;
	};
	static constexpr LineInputImpl<> LineInput;
}
