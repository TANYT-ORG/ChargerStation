/*
 * (c) Michael Gorney 2025
 * I wrote all ts br*h it's mine
 */
#include "Camera.hxx"

#include <glm/gtc/matrix_transform.hpp>

using namespace sui;
using namespace sui::ro;

constexpr glm::vec3 UP{ 0.0f, 1.0f, 0.0f };

Camera::Camera(const glm::vec2& resolution) {
	reset(resolution);
}

void Camera::reset(const glm::vec2& resolution) {
	mProjection = glm::ortho(0.0f, resolution.x, resolution.y, 0.0f);
	mView = glm::identity<glm::mat4>();
}

void Camera::lookAt(const glm::vec3& pos) {
	mView = glm::lookAt(glm::vec3{ 0.0f, 0.0f, 0.0f }, pos, UP);
}
