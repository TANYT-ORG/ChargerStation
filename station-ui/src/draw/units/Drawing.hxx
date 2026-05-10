#pragma once

#include <draw/Traits.hxx>
#include <font/FontManager.hxx>
#include <spatial/Region.hxx>
#include <render/Renderer.hxx>
#include <render/Vertex.hxx>

#include <string>
#include <stack>
#include <variant>

namespace sdu {
	using namespace sui;

	struct Drawing {
		struct QueuedTextDraw {
			ro::Transform mTransform{};
			glm::vec2 mPosition{};
			std::variant<std::string, std::u16string> mText{};
			float mSize = 0.0f;
			Color mColor = Colors::WHITE;
			FontManager::Font mFont = FontManager::Font::Roboto;
		};

		Renderer& mRenderer;
		enum struct Type {
			COLOR,
			MASK
		};
		Type mType = Type::COLOR;

#ifdef __cpp_concepts
		template<typename unit_t, typename... args_t> requires IsDrawUnit<unit_t, args_t...>
#else
		template<typename unit_t, typename... args_t>
#endif
		void draw(args_t&&... args) {
			static_assert(IsDrawUnit<unit_t, args_t...>, "Invalid draw unit type");
			unit_t::draw(*this, std::forward<args_t>(args)...);
		}

#ifdef __cpp_concepts
		template<typename unit_t, typename... args_t> requires std::same_as<unit_t, ro::RenderItem>
#else
		template<typename unit_t, typename... args_t>
#endif
		decltype(auto) draw(args_t... args) {
			return mPass.emplace(std::forward<args_t>(args)...);
		}

#ifdef __cpp_concepts
		template<typename unit_t, typename... args_t> requires IsCalcUnit<unit_t, args_t...>
#else
		template<typename unit_t, typename... args_t>
#endif
		constexpr auto calc(args_t... args) const {
			static_assert(IsCalcUnit<unit_t, args_t...>, "Invalid calc unit type");
			return unit_t::calc(*this, std::forward<args_t>(args)...);
		}

		// Push/pop draw transform
		void pushTransform(const ro::Transform& transform, bool identity = false);
		void popTransform();
		auto& transform() { return mTransformStack.back(); }
		auto& transform() const { return mTransformStack.back(); }

		[[nodiscard]] size_t getFPS() const;
		[[nodiscard]] std::chrono::duration<double> getDeltaTime() const;
		[[nodiscard]] glm::vec2 getRenderScale() const;
		[[nodiscard]] glm::vec4 getSafeArea() const;
		[[nodiscard]] Region getSafeRegion() const;
		[[nodiscard]] glm::vec2 getResolution() const;

		// WARNING: Don't call this directly either
		void draw(const Drawing& other, Color color, const std::optional<Drawing>& mask = std::nullopt);
		void draw(const Drawing& other, const std::optional<Drawing>& mask = std::nullopt);
		// WARNING: You probably want to call draw<Drawing> instead! Avoid calling this directly, you *will* forget things and slip up!
		// (This should be private tbh but it cant be)
		static void draw(Drawing& drawing, const Drawing& draw, const std::optional<Drawing>& mask = std::nullopt);
		static void draw(Drawing& drawing, const Drawing& draw, Color color, const std::optional<Drawing>& mask = std::nullopt);

		// Creates a new drawing, copying the renderer and transform from which has been derived.
		[[nodiscard]] Drawing derive(const Type type = Type::COLOR) const {
			return { mRenderer, type, not mTransformStack.empty() ? std::vector{ transform() } : std::vector<ro::Transform>{} };
		}
		// Derives a mask
		[[nodiscard]] Drawing mask() const {
			return derive(Type::MASK);
		}

		std::vector<ro::Transform> mTransformStack{};
		std::vector<ro::PosColorVertex> mShapeVertices{};
		std::vector<QueuedTextDraw> mQueuedText{};
		ro::PassRef mPass = [&] {
			auto& graph = mRenderer.graph();
			return graph.pass();
		}();

		// Submit's the Drawing's pass to the render graph
		// Only call this if u know what ur doing :)
		// (99% of the time u just wanna call this with the display target just to draw your drawing to the display)
		void submit(std::shared_ptr<ro::RenderTarget> target = nullptr) const;

		operator ro::Sampler() const { // NOLINT(*-explicit-constructor)
			submit();
			return { mPass.handle(), ro::Sampler::gExactCopyFlags };
		}
	};
}
