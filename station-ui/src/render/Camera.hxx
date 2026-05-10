/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#pragma once

#include <glm/mat4x4.hpp>

namespace sui::ro {
	struct Camera {
		Camera() = default;
		Camera(const glm::vec2& resolution);
		~Camera() = default;

		void reset(const glm::vec2& resolution);
		void lookAt(const glm::vec3& pos);

		[[nodiscard]] const glm::mat4& getProjection() const { return mProjection; }
		[[nodiscard]] const glm::mat4& getView() const { return mView; }
	private:
		glm::mat4 mProjection{};
		glm::mat4 mView{};
	};
}