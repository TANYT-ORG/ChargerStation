#pragma once

#include <render/Mesh.hxx>
#include <render/ShaderProgram.hxx>
#include <render/Texture.hxx>
#include <render/Uniform.hxx>
#include <util/fixed_string.hxx>
#include <util/RTTI.hxx>

namespace sui {
	template<typename T>
	struct TypeBlock {
		using type = T;
		constexpr TypeBlock() = default;

		type mValue{};
	};
}
#include <util/TypeStorage.hxx>

#include <cstdint>
#include <optional>

namespace sui::ro {
	template<typename handle_t>
	concept IsVoid = std::is_void_v<handle_t>;
	template<typename handle_t>
	concept NotVoid = not IsVoid<handle_t>;

	template<typename resource_t>
	concept HasHandle = requires(resource_t* a) {
		{ a->handle() } -> NotVoid;
	};

	template<fixed_string resource, typename resource_t, uint32_t resource_hash = RTTI::hash(resource)>
	struct Resource {
		static constexpr auto name = resource;
		static constexpr auto hash = resource_hash;
		using type = resource_t;
		//using handle_type = RTTI::extract_type<decltype(&type::handle)>::ret;
		//static constexpr auto handle = not std::is_void_v<handle_type>;

		[[nodiscard]] bool has() const {
			return mResource.has_value();
		}
		resource_t& get() {
			return mResource.value();
		}
		[[nodiscard]] const resource_t& get() const {
			return mResource.value();
		}
		decltype(auto) emplace(auto&& rsrc) {
			return mResource.emplace(rsrc);
		}
		std::optional<resource_t> mResource{};
	};

	struct RenderResources {
		using resource_storage = TypeStorage<
			Resource<"rect", Mesh<>>,
			Resource<"char", Mesh<VertexBuffer<FontVertex>>>,
			Resource<"blit_m", Mesh<VertexBuffer<PosUVVertex>>>,
			Resource<"poly", ShaderProgram>,
			Resource<"circle", ShaderProgram>,
			Resource<"rounded_rect", ShaderProgram>,
			Resource<"font", ShaderProgram>,
			Resource<"blit_s", ShaderProgram>,
			Resource<"tunnel", ShaderProgram>,
			Resource<"menger", ShaderProgram>,
			Resource<"fractal", ShaderProgram>,
			Resource<"s_tex", Uniform>,
			Resource<"s_mask", Uniform>,
			Resource<"s_curveData", Uniform>,
			Resource<"s_bandData", Uniform>,
			Resource<"u_color", Uniform>,
			Resource<"u_params", Uniform>,
			Resource<"default_mask", Texture>
		>;
		//static_assert(std::is_same_v<Resource<"u_color", Uniform>::handle_type, bgfx::UniformHandle>, "Handle type mismatch");

		RenderResources();

		template<uint32_t hash>
		using resource_block = decltype([] {
			return resource_storage::staticForEach([]<typename resource_t>(TypeBlock<resource_t> block) {
				using resource_type = resource_t;
				static constexpr auto resource_hash = resource_type::hash;
				static constexpr bool v = resource_hash == hash;
				return v;
			});
		}());
		template<uint32_t hash>
		using resource_type = resource_block<hash>::type;

		template<uint32_t hash>
		[[nodiscard]] auto& resource() {
			return mResources.forEach<[]<typename block_t>(block_t block) constexpr {
				using resource_t = block_t::type;
				return resource_t::hash == hash;
			}>().mValue;
		}
		template<uint32_t hash>
		[[nodiscard]] auto& resource() const {
			return mResources.forEach<[]<typename block_t>(block_t block) constexpr {
				using resource_t = block_t::type;
				return resource_t::hash == hash;
			}>().mValue;
		}
		template<uint32_t hash>
		[[nodiscard]] auto& storage() {
			return resource<hash>().mResource;
		}
		template<uint32_t hash>
		[[nodiscard]] const auto& storage() const {
			return resource<hash>().mResource;
		}
		template<fixed_string resource, uint32_t hash = RTTI::hash(resource)>
		[[nodiscard]] auto& get() {
			ASSERT(has<resource>(), "Missing resource " + resource);
			return storage<hash>().value();
		}
		template<fixed_string resource, uint32_t hash = RTTI::hash(resource)>
		[[nodiscard]] const auto& get() const {
			ASSERT(has<resource>(), "Missing resource " + resource);
			return storage<hash>().value();
		}
		template<fixed_string resource, uint32_t hash = RTTI::hash(resource), typename resource_t = resource_type<hash>> requires (resource_t::handle)
		resource_t::handle_type handle() const {
			static_assert(resource_t::handle, "RenderResources::handle() cannot be used for this resource since it doesn't have a handle type");
			return get<resource>().handle();
		}
		template<fixed_string resource, uint32_t hash = RTTI::hash(resource)>
		[[nodiscard]] bool has() const {
			return storage<hash>().has_value();
		}
		template<fixed_string resource, uint32_t hash = RTTI::hash(resource)>
		decltype(auto) store(auto&&... args) {
			if constexpr (std::is_same_v<typename resource_type<hash>::type, Uniform>) {
				return storage<hash>().emplace(resource.c_str(), args...);
			} else {
				return storage<hash>().emplace(std::forward<decltype(args)>(args)...);
			}
		}

		resource_storage mResources{};
	};
}
