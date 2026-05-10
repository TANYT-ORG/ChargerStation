#pragma once

#include <input/MouseInput.hxx>
#include <spatial/Layout.hxx>
#include <draw/units/Drawing.hxx>
#include <draw/units/Rect.hxx>
#include <draw/units/RectRounded.hxx>
#include <ui/Bind.hxx>
#include <util/poof.hxx>

namespace sui {
	template<
		typename member_t = Member,
		consteval_float slider_width_v = 10.0f
	>
	struct ScrollContainerImpl {
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<ScrollContainerImpl<new_member_t, slider_width_v>>();
		}
		template<consteval_float new_width_v = 10.0f>
		consteval decltype(auto) width() const {
			return sui::poof<ScrollContainerImpl<member_t, new_width_v>>();
		}

		[[nodiscard]] float getScroll(auto& state) const {
			static_assert(member_t::valid, "Please supply a float member pointer for the scroll value (between 0.0 and 1.0)");
			return member_t::get(state);
		}
		void setScroll(auto& state, float value) const {
			static_assert(member_t::valid, "Please supply a float member pointer for the scroll value (between 0.0 and 1.0)");
			return member_t::set(state, value);
		}

		bool needScrollbar(Layout& lyt, auto& wrapper) {
			auto content = getContentSize(wrapper);
			return content.y >= lyt.size().y;
		}

		glm::vec2 getContentSize(auto& wrapper) const {
			glm::vec2 contentSize{};
			wrapper.forEach([&](auto& cell) {
				auto& control = cell.control();
				auto& layout = control.layout();
				contentSize = glm::max(contentSize, layout.size());
			});
			return contentSize;
		}

		// The percent of content that is visible
		static float getVisiblePercent(const glm::vec2 contentSize, const Layout& lyt) {
			return lyt.size().y / contentSize.y;
		}

		[[nodiscard]] float getHandleSize(const float percentVisible) const {
			return mScrollArea.size().y * percentVisible;
		}

		[[nodiscard]] Region contentRegion(const Layout& lyt, const bool withScrollbar) const {
			Region region = lyt.region();
			if (withScrollbar) {
				region.setMax(glm::vec2{
					region.max().x - slider_width_v,
					region.max().y
				});
			}
			return region;
		}

		void drawScrollbar(sdu::Drawing& drawing, auto& state, const Layout& lyt, auto& wrapper) {
			const auto containerPos = lyt.pos();
			const auto containerSize = lyt.size();
			mScrollArea.setMin(containerPos + glm::vec2{
				containerSize.x - slider_width_v,
				0.0f
			});
			mScrollArea.setMax(containerPos + containerSize);

			drawing.draw<sdu::RectRounded>(mScrollArea.min(), mScrollArea.max(), 5.0f, Color::from(0xFF3C3C3C));

			auto contentSize = getContentSize(wrapper);
			const float visiblePercent = getVisiblePercent(contentSize, lyt);
			const auto scrollAreaSize = mScrollArea.size();
			const auto handleHeight = getHandleSize(visiblePercent);
			const auto scrollableHeight = scrollAreaSize.y - handleHeight;

			if (not mDragging) {
				glm::vec2 scrollOffset{ 0.0f, scrollableHeight * getScroll(state)};
				mHandle.setMin(mScrollArea.min() + scrollOffset);
				mHandle.setMax(mScrollArea.min() + scrollOffset + glm::vec2{ slider_width_v, handleHeight });
			} else {
				auto scrolled = mHandle.min().y - mScrollArea.min().y;
				scrolled = std::clamp(scrolled, 0.0f, scrollableHeight);
				auto scrollPercent = scrolled / scrollableHeight;
				setScroll(state, scrollPercent);
			}
			mHandle.setPosX(mScrollArea.pos().x);
			mHandle.setPosY(std::clamp(mHandle.pos().y, mScrollArea.pos().y, mScrollArea.pos().y + scrollableHeight));

			drawing.draw<sdu::RectRounded>(mHandle.min(), mHandle.max(), 5.0f, Colors::WHITE);
		}

		void calcLayout(sdu::Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
			wrapper.calcChildLayouts(drawing, state);

			bool withScrollbar = needScrollbar(lyt, wrapper);
			mContentArea.setRegion(contentRegion(lyt, withScrollbar));
			wrapper.forEach([&](auto& cell) {
				auto& child = cell.control().layout();
				child.setMin(mContentArea.min());
				child.setMax(mContentArea.max());
			});
			wrapper.calcChildLayouts(drawing, state);
			const bool updated = needScrollbar(lyt, wrapper);
			if (updated == withScrollbar) {
				return;
			}
			withScrollbar = updated;
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& lyt, auto& wrapper) {
			using namespace sdu;

			mResolution = drawing.getResolution();
			mScale = drawing.getRenderScale();
			static float t = 0.0f;
			t += static_cast<float>(drawing.getDeltaTime().count());

			const float blend = 1.0f - std::pow(0.5f, drawing.getDeltaTime().count() * 36.0f);
			const bool withScrollbar = needScrollbar(lyt, wrapper);
			mContentArea.setRegion(contentRegion(lyt, withScrollbar));
			if (withScrollbar) {
				auto sizeDiff = getContentSize(wrapper) - mContentArea.size();
				auto resolution = drawing.getResolution();
				auto diffNDC = sizeDiff / resolution;
				auto scroll = getScroll(state);
				auto clamped = std::clamp(scroll, 0.0f, 1.0f);
				scroll = std::lerp(scroll, clamped, blend);
				setScroll(state, scroll);
				auto scrollSize = sizeDiff * scroll;

				mScrollSize = glm::lerp(mScrollSize, scrollSize, blend);

				ro::Transform translate;
				translate.translate(glm::vec3{ 0.0f, -mScrollSize.y, 0.0f });

				Drawing controls = drawing.derive();
				controls.pushTransform(translate);
				wrapper.forEach([&](auto& cell) {
					auto& control = cell.control();
					auto& layout = control.layout();
					control.draw(controls, state);
				});
				controls.popTransform();

				Drawing mask = drawing.derive(Drawing::Type::MASK);
				mask.draw<sdu::Rect>(glm::vec2{}, mask.getResolution(), Colors::BLACK);
				mask.draw<sdu::Rect>(mContentArea.min(), mContentArea.max(), Colors::WHITE);

				drawing.draw<Drawing>(controls, mask);

				drawScrollbar(drawing, state, lyt, wrapper);
			} else {
				wrapper.forEach([&](auto& cell) {
					auto& control = cell.control();
					auto& layout = control.layout();
					control.draw(drawing, state);
				});
			}
		}

		void on(MouseButton* event, auto& state, Layout& lyt, auto& wrapper) {
			// If the mouse isn't in the visible region, then don't receive click events!
			if (not lyt.overlaps(event->mPosition)) {
				return;
			}
			mDragging = mHandle.overlaps(event->mPosition) and event->mPressed;
			if (mDragging) {
				mDragOffset = event->mPosition - mHandle.min();
			}

			const bool forwardToChildren = mContentArea.overlaps(event->mPosition);

			// Store the old position
			const auto opos = event->mPosition;

			// Update the event's position for the children
			event->mPosition += glm::vec2{ 0.0f, mScrollSize.y };

			if (forwardToChildren) {
				// Forward event to children
				wrapper.forEach([&](auto& cell) {
					cell.control().on(event, state);
				});
			}

			// Restore the event's position for other controls
			event->mPosition = opos;
		}


		//Math isnt mathing im too stupid
		// I cant even fucking add numbers in my head
		// That's not a joke. Like I literally never learned how.
		// That's ok tho I'll let the computer to the adding and I'll just tell it what to add idk :sob:
		// Ok like obviously I can add numbers but I have to count them out brh
		// Calc 2 & 3 were so rewarding tho 10/10 would take again (in the next life tho...) ty prof. ken
		void on(MouseMotion* event, auto& state, Layout& lyt, auto& wrapper) {
			if (mDragging) {
				mHandle.setPos(event->mPosition - mDragOffset);
			}

			const bool forwardToChildren = mContentArea.overlaps(event->mPosition);

			// Store the old position
			const auto opos = event->mPosition;

			// Update the event's position for the children
			event->mPosition += glm::vec2{ 0.0f, mScrollSize.y };

			if (forwardToChildren) {
				// Forward event to children
				wrapper.forEach([&](auto& cell) {
					cell.control().on(event, state);
				});
			}

			// Restore the event's position for other controls
			event->mPosition = opos;
		}

		void on(MouseScroll* event, auto& state, Layout& lyt, auto& wrapper) {
			if (not mContentArea.overlaps(event->mPosition))
				return;

			auto height = wrapper.template usingCell<0>([](auto& cell) {
				return cell.layout().size().y;
			});
			auto value = getScroll(state);
			// Convert from % scrolled to pixels scrolled
			value *= height;
			value += event->mScroll.y * (lyt.size().y * 0.125f);
			// Convert from pixels scrolled to % scrolled
			value /= height;
			value = std::clamp(value, -0.1f, 1.1f);
			setScroll(state, value);

			// Forward event to children
			wrapper.forEach([&](auto& cell) {
				cell.control().on(event, state);
			});
		}

		Layout mScrollArea{};
		Layout mContentArea{};
		Layout mHandle{};
		glm::vec2 mDragOffset{};
		glm::vec2 mResolution{ 1.0f };
		glm::vec2 mScale{ 1.0f };
		bool mDragging = false;
		glm::vec2 mScrollSize{};
		static inline float mScrollSpeed = 30.0f;
	};
	static constexpr ScrollContainerImpl ScrollContainer{};
}
