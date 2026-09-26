#pragma once

#include <cstdint>

#include <vulkan/vulkan_raii.hpp>

// Owns a Vulkan buffer and the device-memory allocation bound to it.
class Buffer
{
public:
	Buffer() = default;
	Buffer(vk::raii::Device const& device, vk::raii::PhysicalDevice const& physicalDevice,
		vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags memoryProperties);

	Buffer(Buffer const&) = delete;
	Buffer& operator=(Buffer const&) = delete;
	Buffer(Buffer&& other) noexcept;
	Buffer& operator=(Buffer&& other) noexcept;

	[[nodiscard]] vk::raii::Buffer const& handle() const;
	void* map(vk::DeviceSize offset, vk::DeviceSize size);
	void unmap();

private:
	static uint32_t find_memory_type(vk::raii::PhysicalDevice const& physicalDevice,
		uint32_t typeFilter, vk::MemoryPropertyFlags properties);

	// Declaration order is intentional: members are destroyed in reverse order,
	// so the buffer is destroyed before the memory it uses.
	vk::raii::DeviceMemory memory_ = nullptr;
	vk::raii::Buffer handle_ = nullptr;
};
