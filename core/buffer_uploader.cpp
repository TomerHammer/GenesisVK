#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "buffer_uploader.h"

#include <cstring>
#include <utility>

#include "vulkan_context.h"

Buffer BufferUploader::upload(VulkanContext const& vulkanContext, void const* data,
	vk::DeviceSize size, vk::BufferUsageFlags finalUsage)
{
	Buffer stagingBuffer(vulkanContext.device(), vulkanContext.physical_device(), size,
		vk::BufferUsageFlagBits::eTransferSrc,
		vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	std::memcpy(stagingBuffer.map(0, size), data, static_cast<size_t>(size));
	stagingBuffer.unmap();

	Buffer destination(vulkanContext.device(), vulkanContext.physical_device(), size,
		finalUsage | vk::BufferUsageFlagBits::eTransferDst,
		vk::MemoryPropertyFlagBits::eDeviceLocal);

	const vk::CommandBufferAllocateInfo allocateInfo{
		.commandPool = vulkanContext.command_pool(),
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = 1
	};
	vk::raii::CommandBuffer commandBuffer = std::move(
		vk::raii::CommandBuffers(vulkanContext.device(), allocateInfo).front());
	commandBuffer.begin(vk::CommandBufferBeginInfo{ .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
	commandBuffer.copyBuffer(*stagingBuffer.handle(), *destination.handle(), vk::BufferCopy(0, 0, size));
	commandBuffer.end();

	const vk::SubmitInfo submitInfo{
		.commandBufferCount = 1,
		.pCommandBuffers = &*commandBuffer
	};
	vulkanContext.graphics_queue().submit(submitInfo, nullptr);
	vulkanContext.graphics_queue().waitIdle();
	return destination;
}
