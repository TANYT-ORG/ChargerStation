/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/mat4x4.hpp>

#include <bgfx/bgfx.h>

namespace sui::ro {
	struct Transform {
		Transform() = default;
		Transform(const Transform&) = default;
		Transform(const glm::mat4& mat) : mMatrix{mat} {};
		~Transform() = default;

		Transform& translate(const glm::vec3& translation) {
			mMatrix = glm::translate(mMatrix, translation);
			return *this;
		}
		Transform& scale(const glm::vec3& scale) {
			mMatrix = glm::scale(mMatrix, scale);
			return *this;
		}
		Transform& rotate(const glm::vec3& axis, const float angle) {
			mMatrix = glm::rotate(mMatrix, angle, axis);
			return *this;
		}
		Transform transform(const Transform& transform) const {
			return { mMatrix * transform.mMatrix };
		}

		void bind() const {
			bgfx::setTransform(glm::value_ptr(mMatrix));
		}

		[[nodiscard]] const glm::mat4& getMatrix() const { return mMatrix; }
	private:
		glm::mat4 mMatrix = glm::identity<glm::mat4>();
	};
}