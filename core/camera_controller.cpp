#include "camera_controller.h"

#include "camera.h"
#include "window.h"

void CameraController::update(Window& window, Camera& camera, float deltaSeconds)
{
	// Free-fly controls (active only while the window is focused and RMB is held):
	if (!window.is_focused() || !window.is_mouse_button_pressed(GLFW_MOUSE_BUTTON_RIGHT))
	{
		// Stop navigation (mouse release) if navigating. Release the cursor.
		if (navigating_)
		{
			window.set_cursor_captured(false);
			navigating_ = false;
		}
		return;
	}
	// Start navigation (mouse capture) if not already navigating. 
	// Reset the mouse baseline to prevent a sudden rotation.
	if (!navigating_)
	{
		window.set_cursor_captured(true);
		const auto [x, y] = window.cursor_position();
		previousCursorX_ = x;
		previousCursorY_ = y;
		navigating_ = true;
	}

	const auto [x, y] = window.cursor_position();
	camera.set_orientation(
		camera.yaw() - static_cast<float>(x - previousCursorX_) * mouseSensitivity_,
		camera.pitch() - static_cast<float>(y - previousCursorY_) * mouseSensitivity_);
	previousCursorX_ = x;
	previousCursorY_ = y;

	glm::vec3 movement(0.0f);
	if (window.is_key_pressed(GLFW_KEY_W)) movement += camera.forward();
	if (window.is_key_pressed(GLFW_KEY_S)) movement -= camera.forward();
	if (window.is_key_pressed(GLFW_KEY_D)) movement += camera.right();
	if (window.is_key_pressed(GLFW_KEY_A)) movement -= camera.right();
	if (window.is_key_pressed(GLFW_KEY_E)) movement.z += 1.0f;
	if (window.is_key_pressed(GLFW_KEY_Q)) movement.z -= 1.0f;

	// Normalize movement to prevent faster diagonal movement.
	if (glm::dot(movement, movement) > 0.0f)
	{
		const bool shift = window.is_key_pressed(GLFW_KEY_LEFT_SHIFT) || window.is_key_pressed(GLFW_KEY_RIGHT_SHIFT);
		const float speed = movementSpeed_ * (shift ? shiftMultiplier_ : 1.0f);
		camera.set_position(camera.position() + glm::normalize(movement) * speed * deltaSeconds);
	}
}
