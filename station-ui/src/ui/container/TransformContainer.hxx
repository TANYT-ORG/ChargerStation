#pragma once

#include <draw/units/Drawing.hxx>
#include <render/Transform.hxx>
#include <ui/Bind.hxx>
#include <util/poof.hxx>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/mat4x4.hpp>

#include <type_traits>

namespace sui {
	template<
		typename matrix_member_t = Member,
		typename pos_member_t = Member,
		typename scale_member_t = Member,
		typename rotation_axis_t = Member,
		typename rotation_value_t = Member
	>
	struct TransformContainerImpl {
		using matrix_member_type = matrix_member_t;
		using pos_member_type = pos_member_t;
		using scale_member_type = scale_member_t;
		using rotation_axis_type = rotation_axis_t;
		using rotation_value_type = rotation_value_t;

		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) uses() const {
			return sui::poof<TransformContainerImpl<new_member_t, pos_member_type, scale_member_type, rotation_axis_type, rotation_value_type>>();
		}
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) matrix() const {
			return sui::poof<TransformContainerImpl<new_member_t, pos_member_type, scale_member_type, rotation_axis_type, rotation_value_type>>();
		}
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) position() const {
			static_assert(new_member_t::valid, "Invalid member for position");
			return sui::poof<TransformContainerImpl<matrix_member_type, new_member_t, scale_member_type, rotation_axis_type, rotation_value_type>>();
		}
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) scale() const {
			return sui::poof<TransformContainerImpl<matrix_member_type, pos_member_type, new_member_t, rotation_axis_type, rotation_value_type>>();
		}
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) rotation_axis() const {
			return sui::poof<TransformContainerImpl<matrix_member_type, pos_member_type, scale_member_type, new_member_t, rotation_value_type>>();
		}
		template<auto new_member_v, typename new_member_t = Member::var<new_member_v>>
		consteval decltype(auto) rotation_value() const {
			return sui::poof<TransformContainerImpl<matrix_member_type, pos_member_type, scale_member_type, rotation_axis_type, new_member_t>>();
		}

		template<typename value_t>
		static constexpr bool Mat4Like = requires(const std::remove_cvref_t<value_t>& value) {
			glm::mat4{ value };
		};

		template<typename value_t>
		static constexpr bool RotationAxisLike = requires(const std::remove_cvref_t<value_t>& value) {
			glm::vec3{ value };
		};

		template<typename value_t>
		static glm::vec3 toTranslationVec3(const value_t& value) {
			using clean_t = std::remove_cvref_t<value_t>;
			if constexpr (std::is_arithmetic_v<clean_t>) {
				return glm::vec3{ static_cast<float>(value), 0.0f, 0.0f };
			} else if constexpr (requires { glm::vec2{ value }; }) {
				return glm::vec3{ glm::vec2{ value }, 0.0f };
			} else if constexpr (requires { glm::vec3{ value }; }) {
				return glm::vec3{ value };
			} else {
				return glm::vec3{};
			}
		}

		template<typename value_t>
		static glm::vec3 toScaleVec3(const value_t& value) {
			using clean_t = std::remove_cvref_t<value_t>;
			if constexpr (std::is_arithmetic_v<clean_t>) {
				const auto scalar = static_cast<float>(value);
				return glm::vec3{ scalar, scalar, 1.0f };
			} else if constexpr (requires { glm::vec2{ value }; }) {
				return glm::vec3{ glm::vec2{ value }, 1.0f };
			} else if constexpr (requires { glm::vec3{ value }; }) {
				return glm::vec3{ value };
			} else {
				return glm::vec3{ 1.0f };
			}
		}

		void draw(sdu::Drawing& drawing, auto& state, Layout& layout, auto& wrapper) {
			glm::mat4 matrix = glm::identity<glm::mat4>();

			if constexpr (matrix_member_type::valid) {
				using matrix_value_t = decltype(matrix_member_type::get(state));
				if constexpr (
					Mat4Like<matrix_value_t> and
					requires(decltype(state)& bound_state, const glm::mat4& bound_matrix) {
						{ matrix_member_type::get(bound_state) };
						matrix_member_type::set(bound_state, bound_matrix);
					}
				) {
					matrix = glm::mat4{ matrix_member_type::get(state) };
				}
			}

			if constexpr (pos_member_type::valid) {
				matrix = glm::translate(matrix, toTranslationVec3(pos_member_type::get(state)));
			}
			if constexpr (scale_member_type::valid) {
				matrix = glm::scale(matrix, toScaleVec3(scale_member_type::get(state)));
			}
			if constexpr (rotation_axis_type::valid and rotation_value_type::valid) {
				using rotation_axis_value_t = decltype(rotation_axis_type::get(state));
				using rotation_value_value_t = decltype(rotation_value_type::get(state));
				if constexpr (
					RotationAxisLike<rotation_axis_value_t> and
					std::is_arithmetic_v<std::remove_cvref_t<rotation_value_value_t>>
				) {
					matrix = glm::rotate(matrix, rotation_value_type::get(state), glm::vec3{ rotation_axis_type::get(state) });
				}
			}

			if constexpr (matrix_member_type::valid) {
				matrix_member_type::set(state, matrix);
			}

			ro::Transform transform{ matrix };
			drawing.pushTransform(transform);
			wrapper.forEach([&](auto& cell) {
				cell.control().draw(drawing, state);
			});
			drawing.popTransform();
		}
	};
	static constexpr TransformContainerImpl TransformContainer;
}
