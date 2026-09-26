#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "buffer.h"

#include <stdexcept>
#include <utility>

Buffer::Buffer(vk::raii::Device const& device, vk::raii::PhysicalDevice const& physicalDevice,
	vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags memoryProperties)
{
	const vk::BufferCreateInfo bufferInfo{
		.size = size,
		.usage = usage,
		.sharingMode = vk::SharingMode::eExclusive
	};
	handle_ = vk::raii::Buffer(device, bufferInfo);

	const auto requirements = handle_.getMemoryRequirements();
	const vk::MemoryAllocateInfo allocateInfo{
		.allocationSize = requirements.size,
		.memoryTypeIndex = find_memory_type(physicalDevice, requirements.memoryTypeBits, memoryProperties)
	};
	memory_ = vk::raii::DeviceMemory(device, allocateInfo);
	handle_.bindMemory(*memory_, 0);
}

Buffer::Buffer(Buffer&& other) noexcept
	: memory_(std::move(other.memory_)), handle_(std::move(other.handle_))
{
}

Buffer& Buffer::operator=(Buffer&& other) noexcept
{
	if (this != &other)
	{
		// Release in dependency order before taking ownership of the new pair.
		handle_ = nullptr;
		memory_ = nullptr;
		memory_ = std::move(other.memory_);
		handle_ = std::move(other.handle_);
	}
	return *this;
}

vk::raii::Buffer const& Buffer::handle() const
{
	return handle_;
}

void* Buffer::map(vk::DeviceSize offset, vk::DeviceSize size)
{
	return memory_.mapMemory(offset, size);
}

void Buffer::unmap()
{
	memory_.unmapMemory();
}

uint32_t Buffer::find_memory_type(vk::raii::PhysicalDevice const& physicalDevice,
	uint32_t typeFilter, vk::MemoryPropertyFlags properties)
{
	const auto memoryProperties = physicalDevice.getMemoryProperties();
	for (uint32_t i = 0; i < memoryProperties.memoryTypeCount; ++i)
	{
		if ((typeFilter & (1u << i)) &&
			(memoryProperties.memoryTypes[i].propertyFlags & properties) == properties)
		{
			return i;
		}
	}
	throw std::runtime_error("Failed to find suitable memory type for buffer");
}
