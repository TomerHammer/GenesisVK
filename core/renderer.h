#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include <vulkan/vulkan_raii.hpp>

#include "depth_attachment.h"

class Swapchain;
class VulkanContext;

// Owns frame synchronization and command buffers, and coordinates rendering,
// queue submission, presentation, and swapchain recreation.
class Renderer
{
public:
	static constexpr uint32_t MAX_FRAMES_IN_FLIGHT = 2;

	using SceneRecorder = std::function<void(vk::raii::CommandBuffer&, uint32_t frameIndex)>;
	using SwapchainRecreatedCallback = std::function<void()>;

	Renderer(VulkanContext const& vulkanContext, Swapchain& swapchain, SwapchainRecreatedCallback onSwapchainRecreated);
	[[nodiscard]] vk::Format depth_format() const { return depthFormat_; }

	// main rendering function:
	// 1. Wait for the fence of the current frame to ensure the GPU has finished rendering the previous frame.
	// 2. Acquire the next image from the swapchain, signaling the imageAvailableSemaphore when it's ready.
	// 3. Check if the swapchain is out of date or suboptimal, and recreate it if necessary.
	// 4. Reset the fence for the current frame and *RECORD* the command buffer for rendering.
	// 5. Submit the command buffer to the graphics queue.
	// 6. Present the rendered image to the swapchain and check if recreation is needed again.
	// 7. Update the frame index for the next frame.
	void draw_frame(SceneRecorder const& recordScene);

	// Notify the renderer that the framebuffer has been resized.
	void notify_framebuffer_resized();

private:
	// create MAX_FRAMES_IN_FLIGHT command buffers from pool 
	void create_command_buffers();

	// create 2 types of semaphores and a single type of fence 
	void create_sync_objects();
	void create_depth_attachments();

	// checks if the swapchain need to be recreated.
	// 1. Recreates the swapchain, per-image semaphores, and per-frame depth attachments.
	// 2. If the onSwapchainRecreated_ callback is set, it calls it after recreating the swapchain.
	// 3. It resets the framebufferResized_ flag to false.
	void recreate_swapchain();

	// records the command buffer for the current frame.
	void record_command_buffer(uint32_t imageIndex, SceneRecorder const& recordScene);
	
	// transitions the image layout of the swapchain image at the given index from oldLayout to newLayout.
	void transition_image_layout(vk::raii::CommandBuffer& commandBuffer, uint32_t imageIndex,
		vk::ImageLayout oldLayout, vk::ImageLayout newLayout,
		vk::AccessFlags2 srcAccessMask, vk::AccessFlags2 dstAccessMask,
		vk::PipelineStageFlags2 srcStageMask, vk::PipelineStageFlags2 dstStageMask);

	VulkanContext const& vulkanContext_;
	Swapchain& swapchain_;
	SwapchainRecreatedCallback onSwapchainRecreated_;
	vk::Format depthFormat_;
	std::vector<DepthAttachment> depthAttachments_;
	std::vector<vk::raii::CommandBuffer> commandBuffers_;
	std::vector<vk::raii::Semaphore> imageAvailableSemaphores_;
	std::vector<vk::raii::Semaphore> renderFinishedSemaphores_;
	std::vector<vk::raii::Fence> inFlightFences_;
	uint32_t frameIndex_ = 0;
	bool framebufferResized_ = false;
};
