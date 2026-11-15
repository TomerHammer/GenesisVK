#pragma once

#include <cstdint>

#include <vulkan/vulkan_raii.hpp>

struct ImGuiContext;
class Swapchain;
class VulkanContext;
class Window;

class MainGui
{
public:
	MainGui(Window const& window, VulkanContext const& vulkanContext,
		Swapchain const& swapchain, vk::Format depthFormat);
	~MainGui();

	MainGui(MainGui const&) = delete;
	MainGui& operator=(MainGui const&) = delete;

	void begin_frame();
	void end_frame();
	void record(vk::raii::CommandBuffer const& commandBuffer);

	// Call after swapchain recreation, when the device is idle.
	void update_swapchain(Swapchain const& swapchain);

private:
	void shutdown();

	VulkanContext const& vulkanContext_;
	vk::Format depthFormat_;
	ImGuiContext* context_;
	vk::Format colorFormat_ = vk::Format::eUndefined;
	uint32_t minImageCount_ = 0;
	uint32_t imageCount_ = 0;
};
