#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <utility>

#include <vulkan/vulkan_raii.hpp>
#include <GLFW/glfw3.h>


class Window
{
	using resizeCallback = std::function<void(int, int)>;
public:
	Window(uint32_t width = 800, uint32_t height = 600, std::string windowName = "GenesisVK");

	~Window();

	bool should_close() const;
	bool is_key_pressed(int key) const;
	bool is_mouse_button_pressed(int button) const;
	bool is_focused() const;
	std::pair<double, double> cursor_position() const;
	void set_cursor_captured(bool captured);

	// Polls for and processes events
	static void sync();

	// Returns a pair containing the number of required extensions and a pointer to an array of extension names
	std::pair<uint32_t, const char**> get_required_extensions() const;

	vk::raii::SurfaceKHR create_surface(vk::raii::Instance& instance) const;

	void getFramebufferSize(int& width, int& height) const;

	void set_framebuffer_resize_callback(const resizeCallback &callback);

	static void wait();

private:
	GLFWwindow* window_ = nullptr;
	resizeCallback callback_;
};
