#pragma once

#include <vulkan/vulkan_raii.hpp>

#include "buffer.h"

class VulkanContext;

// Uploads CPU data through a temporary staging buffer into device-local memory,
// used for single time uploads.
class BufferUploader
{
public:
	static Buffer upload(VulkanContext const& vulkanContext, void const* data,
		vk::DeviceSize size, vk::BufferUsageFlags finalUsage);
};
