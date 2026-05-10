/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <bgfx/bgfx.h>
#include <glm/detail/qualifier.hpp>
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>
#include <magic_enum/magic_enum.hpp>

#include <utility>

namespace sui::ro {
	namespace detail {
		// Primary template: catches all unsupported types
		template <typename T>
		struct AttributeValueTraits {
			static constexpr bool normalized = false;
		};

		// Specialization for glm::vec<N, T, P>
		template <glm::length_t L, typename T, glm::qualifier Q>
		struct AttributeValueTraits<glm::vec<L, T, Q>> {
    		static constexpr glm::length_t components = L;
    		using value_type = T;
			static constexpr glm::qualifier qualifier = Q;
			static constexpr bgfx::AttribType::Enum attribType = bgfx::AttribType::Float;
			static constexpr bool normalized = false;
		};

		// Specialization for float
		template<> struct AttributeValueTraits<float> {
    		static constexpr size_t components = 1;
    		using value_type = float;
			static constexpr bgfx::AttribType::Enum attribType = bgfx::AttribType::Float;
			static constexpr bool normalized = false;
		};

		// Specialization for int16_t
		template<> struct AttributeValueTraits<int16_t> {
    		static constexpr size_t components = 1;
    		using value_type = int16_t;
			static constexpr bgfx::AttribType::Enum attribType = bgfx::AttribType::Int16;
			static constexpr bool normalized = false;
		};

		// Specialization for uint8_t
		template<> struct AttributeValueTraits<uint8_t> {
    		static constexpr size_t components = 1;
    		using value_type = uint8_t;
			static constexpr bgfx::AttribType::Enum attribType = bgfx::AttribType::Uint8;
			static constexpr bool normalized = true;
		};

		// Specialization for uint32_t
		template<> struct AttributeValueTraits<uint32_t> {
    		static constexpr size_t components = 4;
    		using value_type = uint8_t;
			static constexpr bgfx::AttribType::Enum attribType = bgfx::AttribType::Uint8;
			static constexpr bool normalized = true;
		};

		template<typename attribute_t, typename... next_t>
		struct AttributeContainer {
			using next_container = AttributeContainer<next_t...>;
			attribute_t mAttribute;
			next_container mNext{};

			constexpr AttributeContainer() = default;
			constexpr AttributeContainer(const AttributeContainer&) = default;
			constexpr AttributeContainer(AttributeContainer&&) = default;
			constexpr AttributeContainer& operator=(const AttributeContainer&) = default;
			constexpr AttributeContainer& operator=(AttributeContainer&&) = default;
			constexpr AttributeContainer(attribute_t attribute, next_t... next) : mAttribute(attribute), mNext(next...) {}

			template<bgfx::Attrib::Enum attrib>
			static consteval bool has() {
				return attribute_t::template is<attrib>() || next_container::template has<attrib>();
			}
			template<bgfx::Attrib::Enum attrib>
			consteval auto& get() {
				if constexpr (attribute_t::template is<attrib>()) {
					return mAttribute;
				} else {
					return mNext.template get<attrib>();
				}
			}
			static constexpr void forEach(auto&& callback) {
				callback(sAttributeObject);
				next_container::forEach(callback);
			}

		private:
			static constexpr attribute_t sAttributeObject{};
		};
		template<typename attribute_t>
		struct AttributeContainer<attribute_t> {
			attribute_t mAttribute;

			constexpr AttributeContainer() = default;
			constexpr AttributeContainer(const AttributeContainer&) = default;
			constexpr AttributeContainer(AttributeContainer&&) = default;
			constexpr AttributeContainer& operator=(const AttributeContainer&) = default;
			constexpr AttributeContainer& operator=(AttributeContainer&&) = default;
			constexpr AttributeContainer(const auto& attribute) : mAttribute(attribute) {}

			template<bgfx::Attrib::Enum attrib>
			static consteval bool has() {
				return attribute_t::template is<attrib>();
			}
			template<bgfx::Attrib::Enum attrib, std::enable_if_t<attribute_t::template is<attrib>()> = true>
			consteval auto& get() {
				return mAttribute;
			}
			static constexpr void forEach(auto&& callback) {
				callback(sAttributeObject);
			}

		private:
			static constexpr attribute_t sAttributeObject{};
		};
	}

	template<bgfx::Attrib::Enum type, typename value_t>
	struct VertexAttribute {
		using value_type = value_t;
		static constexpr bgfx::Attrib::Enum attrib_type = type;
		using traits_type = detail::AttributeValueTraits<value_t>;
		value_t mValue{};

		constexpr VertexAttribute() = default;
		constexpr VertexAttribute(const VertexAttribute&) = default;
		constexpr VertexAttribute(VertexAttribute&&) = default;
		VertexAttribute& operator=(const VertexAttribute&) = default;
		VertexAttribute& operator=(VertexAttribute&&) = default;
		//constexpr VertexAttribute(value_t value) : mValue(value) {}
		constexpr VertexAttribute(auto&&... value) : mValue(value...) {}

		explicit operator value_t() {
			return mValue;
		}

		static constexpr void addToLayout(bgfx::VertexLayout& layout) {
			layout = layout.add(type, traits_type::components, traits_type::attribType, traits_type::normalized);
		}

		template<bgfx::Attrib::Enum attrib>
		static consteval bool is() {
			return static_cast<int>(type) == static_cast<int>(attrib);
		}
	};

	template<typename... attribute_t>
	struct Vertex
	{
		using attributes_type = detail::AttributeContainer<attribute_t...>;

		constexpr Vertex() = default;
		constexpr Vertex(const Vertex&) = default;
		constexpr Vertex(Vertex&&) = default;
		Vertex& operator=(const Vertex&) = default;
		Vertex& operator=(Vertex&&) = default;
		template<typename... arg_t>
		constexpr Vertex(arg_t&&... args) : mAttributes(args...) {}

		static inline auto mLayout = []() -> bgfx::VertexLayout {
			static bgfx::VertexLayout layout;
			layout = layout.begin();
			attributes_type::forEach([&]<typename attrib_t>(attrib_t&) {
				attrib_t::addToLayout(layout);
			});
			layout.end();
			return layout;
		}();

		template<bgfx::Attrib::Enum attrib>
		consteval auto& attr() {
			static_assert(attributes_type::template has<attrib>(), "Attempting to access non-existent vertex attribute.");
			return mAttributes.template get<attrib>();
		}
		template<bgfx::Attrib::Enum attrib>
		constexpr auto& attr() const {
			static_assert(attributes_type::template has<attrib>(), "Attempting to access non-existent vertex attribute.");
			return mAttributes.template get<attrib>();
		}

		operator attributes_type() const {
			return mAttributes;
		}
	private:
		attributes_type mAttributes;
	};

	using PosColorVertex = Vertex<
		VertexAttribute<bgfx::Attrib::Position, glm::vec3>,
		VertexAttribute<bgfx::Attrib::Color0, uint32_t>
	>;
	static_assert(sizeof(PosColorVertex) == 16);
	static_assert(std::is_trivially_copyable_v<PosColorVertex>, "Vertex types must be trivially copyable");

	using PosUVVertex = Vertex<
		VertexAttribute<bgfx::Attrib::Position, glm::vec3>,
		VertexAttribute<bgfx::Attrib::TexCoord0, glm::vec2>
	>;
	// Slug font vertices carry object-space position/normal, render coordinates,
	// and packed glyph addressing plus banding parameters.
	using FontVertex = Vertex<
		VertexAttribute<bgfx::Attrib::Position, glm::vec4>,
		VertexAttribute<bgfx::Attrib::TexCoord0, glm::vec4>,
		VertexAttribute<bgfx::Attrib::TexCoord1, glm::vec4>,
		VertexAttribute<bgfx::Attrib::TexCoord2, glm::vec4>
	>;
	// Vertex type for line rendering
	using LineVertex = Vertex<
		VertexAttribute<bgfx::Attrib::Position, glm::vec3>,
		VertexAttribute<bgfx::Attrib::Normal, glm::vec3>,
		VertexAttribute<bgfx::Attrib::Tangent, glm::vec3>,
		VertexAttribute<bgfx::Attrib::TexCoord0, glm::vec2>
	>;
}
