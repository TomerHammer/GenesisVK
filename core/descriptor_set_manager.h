#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan_raii.hpp>

class Buffer;
class VulkanContext;

// Owns a descriptor set layout, its allocation pool, and the allocated sets.
class DescriptorSetManager
{
public:
	DescriptorSetManager(VulkanContext const& vulkanContext,
		std::vector<vk::DescriptorSetLayoutBinding> bindings,
		std::vector<vk::DescriptorPoolSize> poolSizes,
		uint32_t setCount);

	[[nodiscard]] vk::raii::DescriptorSetLayout const& layout() const;
	[[nodiscard]] vk::raii::DescriptorSet const& set(uint32_t index) const;

	// Writes a buffer descriptor to the specified set and binding.
	// setIndex: index of allocated set to write to
	void write_buffer(uint32_t setIndex, uint32_t binding, vk::DescriptorType descriptorType,
		Buffer const& buffer, vk::DeviceSize offset, vk::DeviceSize range);

private:
	vk::raii::Device const& device_;
	vk::raii::DescriptorSetLayout layout_ = nullptr;
	vk::raii::DescriptorPool pool_ = nullptr;
	std::vector<vk::raii::DescriptorSet> sets_;
};
