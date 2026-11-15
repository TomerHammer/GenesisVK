#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan_raii.hpp>

class VulkanContext;
class Window;

// Owns the swapchain and the image views created for its images.
class Swapchain
{
public:
	Swapchain(VulkanContext const& vulkanContext, Window const& window, vk::raii::SurfaceKHR const& surface);

	// Recreates a swapchain:
	// 1. Waits for a usable framebuffer (not minimized).
	// 2. if the window is closing while minimized, returns false.
	// 3. Waits for the device to be idle (all operations completed).
	// 4. Clears the image views and images.
	// 5. Creates a new swapchain and its image views.
	bool recreate();

	[[nodiscard]] vk::raii::SwapchainKHR const& handle() const;
	[[nodiscard]] std::vector<vk::Image> const& images() const;
	[[nodiscard]] std::vector<vk::raii::ImageView> const& image_views() const;
	[[nodiscard]] vk::SurfaceFormatKHR surface_format() const;
	[[nodiscard]] vk::Extent2D extent() const;
	[[nodiscard]] uint32_t min_image_count() const { return minImageCount_; }

private:
	// Create the swapchain and its image views
	void create();

	// Create an image view for each swapchain image
	void create_image_views();

	// Choose the minimum number of images for the swapchain based on the surface capabilities
	// if the surface capabilities specify a maximum number of images, clamp to that
	// otherwise use the minimum number of images specified by the surface capabilities
	uint32_t choose_min_image_count(vk::SurfaceCapabilitiesKHR const& capabilities) const;

	// Choose the swapchain extent based on the surface capabilities and the window size
	// if the surface capabilities specify a current extent, use that
	// otherwise use the window size clamped to the min and max extents
	vk::Extent2D choose_extent(vk::SurfaceCapabilitiesKHR const& capabilities) const;

	// Choose the present mode for the swapchain based on the available present modes
	// prefer mailbox mode (triple buffering) if available, otherwise use fifo mode
	vk::PresentModeKHR choose_present_mode(std::vector<vk::PresentModeKHR> const& availableModes) const;

	// Choose the surface format for the swapchain based on the available surface formats
	// prefer a format with SRGB color space and 8-bit components
	vk::SurfaceFormatKHR choose_surface_format(std::vector<vk::SurfaceFormatKHR> const& availableFormats) const;

	VulkanContext const& vulkanContext_;
	Window const& window_;
	vk::raii::SurfaceKHR const& surface_;
	vk::raii::SwapchainKHR handle_ = nullptr;
	std::vector<vk::Image> images_;
	uint32_t minImageCount_ = 0;
	vk::SurfaceFormatKHR surfaceFormat_;
	vk::Extent2D extent_;
	std::vector<vk::raii::ImageView> imageViews_;
};
