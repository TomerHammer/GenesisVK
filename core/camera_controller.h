#pragma once
#include "../igui.h"

class Camera;
class Window;

// Free-fly controls (active only while the window is focused and RMB is held):
// - Hold right mouse: capture the cursor; move the mouse to look around.
// - W/S: move forward/backward along the view direction.
// - A/D: move left/right relative to the view.
// - Q/E: move down/up along world Z.
// - Either Shift: multiply the configured movement speed by 4.
// Combined movement is normalized and clamped above the terrain.
// Mouse sensitivity is 0.1 degrees/pixel; pitch is limited to +/-89 degrees.
// Releasing RMB or losing focus releases the cursor and stops navigation.
// Starting capture resets the mouse baseline to prevent a sudden rotation.
class CameraController : public IGui
{
public:
	CameraController();
	void update(Window& window, Camera& camera, float deltaSeconds, float featureSize, float heightScale);
	static void clamp_to_ground(Camera& camera, float featureSize, float heightScale);
	void draw_controls() override;

private:
	bool navigating_ = false;
	double previousCursorX_ = 0.0;
	double previousCursorY_ = 0.0;
	float movement_speed_{2.0f};

	static constexpr float shiftMultiplier_ = 4.0f;
	static constexpr float mouseSensitivity_ = 0.1f;
	static constexpr float groundClearance_ = 1.0f;
};
