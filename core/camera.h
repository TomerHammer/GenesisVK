#pragma once

#include <glm/glm.hpp>

// Right-handed, Z-up perspective camera. Angles are expressed in degrees.
class Camera
{
public:
	const glm::vec3& position() const;
	void set_position(const glm::vec3& position);
	float yaw() const;
	float pitch() const;
	void set_orientation(float yawDegrees, float pitchDegrees);
	void set_perspective(float verticalFovDegrees, float nearPlane, float farPlane);

	glm::vec3 forward() const;
	glm::vec3 right() const;
	glm::mat4 view_matrix() const;
	glm::mat4 projection_matrix(float aspectRatio) const;

private:
	glm::vec3 position_{2.0f, 2.0f, 2.0f};
	float yawDegrees_ = -135.0f;
	float pitchDegrees_ = -35.2643897f;
	float verticalFovDegrees_ = 45.0f;
	float nearPlane_ = 0.1f;
	float farPlane_ = 10000.0f;
};
