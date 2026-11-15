#include "window.h"

#include <stdexcept>

Window::Window(uint32_t width, uint32_t height, std::string windowName)
{
	if (!glfwInit()) {
		throw std::runtime_error("Failed to initialize GLFW");
	}

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE,GLFW_TRUE);

	window_ = glfwCreateWindow(width, height, windowName.c_str(), nullptr, nullptr);
	if (!window_) {
		glfwTerminate();
		throw std::runtime_error("Failed to create GLFW window");
	}

	// Set the user pointer to this instance of Window for use in the callback
	glfwSetWindowUserPointer(window_, this);
	glfwSetKeyCallback(window_, [](GLFWwindow* window, int key, int, int action, int) {
		auto* self = static_cast<Window*>(glfwGetWindowUserPointer(window));
		if (action == GLFW_PRESS && self->keyPressCallback_)
		{
			self->keyPressCallback_(key);
		}
	});
	glfwSetFramebufferSizeCallback(window_, [](GLFWwindow* window, int width, int height) {
			if (auto win = static_cast<Window*>(glfwGetWindowUserPointer(window)); win && win->callback_) {
				win->callback_(width, height);
			}
		});
}

Window::~Window()
{
	if (window_) {
		glfwDestroyWindow(window_);
	}
	glfwTerminate();
}

bool Window::should_close() const
{
	return glfwWindowShouldClose(window_);
}

void Window::sync()
{
	glfwPollEvents();
}

bool Window::is_key_pressed(int key) const
{
	return glfwGetKey(window_, key) == GLFW_PRESS;
}

bool Window::is_mouse_button_pressed(int button) const
{
	return glfwGetMouseButton(window_, button) == GLFW_PRESS;
}

bool Window::is_focused() const
{
	return glfwGetWindowAttrib(window_, GLFW_FOCUSED) == GLFW_TRUE;
}

std::pair<double, double> Window::cursor_position() const
{
	double x, y;
	glfwGetCursorPos(window_, &x, &y);
	return {x, y};
}

void Window::set_cursor_captured(bool captured)
{
	glfwSetInputMode(window_, GLFW_CURSOR, captured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
}

std::pair<uint32_t, const char**> Window::get_required_extensions() const
{
	uint32_t glfwExtensionsCount = 0;
	auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionsCount);

	return { glfwExtensionsCount,glfwExtensions };
}

vk::raii::SurfaceKHR Window::create_surface(vk::raii::Instance& instance) const
{
	VkSurfaceKHR surface = nullptr;
	VkResult result = glfwCreateWindowSurface(static_cast<VkInstance>(*instance), window_, nullptr, &surface);
	if (result != VK_SUCCESS) {
		throw std::runtime_error("Failed to create window surface");
	}
	return vk::raii::SurfaceKHR(instance, surface);
}

void Window::getFramebufferSize(int& width, int& height) const
{
	glfwGetFramebufferSize(window_, &width, &height);
}

void Window::set_framebuffer_resize_callback(const resizeCallback &callback)
{
	callback_ = callback;
}

void Window::wait()
{
	glfwWaitEvents();
}

void Window::set_key_press_callback(keyPressCallback callback)
{
	keyPressCallback_ = std::move(callback);
}
