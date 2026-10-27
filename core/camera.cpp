#include "camera.h"

#include <algorithm>
#include <cmath>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

const glm::vec3& Camera::position() const
{
	return position_;
}

void Camera::set_position(const glm::vec3& position)
{
	position_ = position;
}

float Camera::yaw() const
{
	return yawDegrees_;
}

float Camera::pitch() const
{
	return pitchDegrees_;
}

void Camera::set_orientation(float yawDegrees, float pitchDegrees)
{
	yawDegrees_ = std::remainder(yawDegrees, 360.0f);
	pitchDegrees_ = std::clamp(pitchDegrees, -89.0f, 89.0f);
}

void Camera::set_perspective(float verticalFovDegrees, float nearPlane, float farPlane)
{
	verticalFovDegrees_ = verticalFovDegrees;
	nearPlane_ = nearPlane;
	farPlane_ = farPlane;
}

glm::vec3 Camera::forward() const
{
	const float yawRadians = glm::radians(yawDegrees_);
	const float pitchRadians = glm::radians(pitchDegrees_);
	// cos(pitch) gives the horizontal component of the forward vector, sin(pitch) gives the vertical component.
	// applying trigonometry using the yaw angle gives the x and y components of the horizontal component.
	return {std::cos(pitchRadians) * std::cos(yawRadians),
		std::cos(pitchRadians) * std::sin(yawRadians), std::sin(pitchRadians)};
}

glm::vec3 Camera::right() const
{
	return glm::normalize(glm::cross(forward(), glm::vec3(0.0f, 0.0f, 1.0f)));
}

glm::mat4 Camera::view_matrix() const
{
	return glm::lookAtRH(position_, position_ + forward(), glm::vec3(0.0f, 0.0f, 1.0f));
}

glm::mat4 Camera::projection_matrix(float aspectRatio) const
{
	// The renderer already flips Y with a negative-height viewport.
	return glm::perspectiveRH_ZO(glm::radians(verticalFovDegrees_), aspectRatio, nearPlane_, farPlane_);
}
