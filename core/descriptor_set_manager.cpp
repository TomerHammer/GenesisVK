#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "descriptor_set_manager.h"

#include "buffer.h"
#include "vulkan_context.h"

DescriptorSetManager::DescriptorSetManager(VulkanContext const& vulkanContext,
	std::vector<vk::DescriptorSetLayoutBinding> bindings,
	std::vector<vk::DescriptorPoolSize> poolSizes,
	uint32_t setCount)
	: device_(vulkanContext.device())
{
	const vk::DescriptorSetLayoutCreateInfo layoutInfo{
		.bindingCount = static_cast<uint32_t>(bindings.size()),
		.pBindings = bindings.data()
	};
	layout_ = vk::raii::DescriptorSetLayout(device_, layoutInfo);

	const vk::DescriptorPoolCreateInfo poolInfo{
		.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet,
		.maxSets = setCount,
		.poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
		.pPoolSizes = poolSizes.data()
	};
	pool_ = vk::raii::DescriptorPool(device_, poolInfo);

	std::vector<vk::DescriptorSetLayout> layouts(setCount, *layout_);
	const vk::DescriptorSetAllocateInfo allocateInfo{
		.descriptorPool = *pool_,
		.descriptorSetCount = setCount,
		.pSetLayouts = layouts.data()
	};
	sets_ = device_.allocateDescriptorSets(allocateInfo);
}

vk::raii::DescriptorSetLayout const& DescriptorSetManager::layout() const
{
	return layout_;
}

vk::raii::DescriptorSet const& DescriptorSetManager::set(uint32_t index) const
{
	return sets_.at(index);
}

void DescriptorSetManager::write_buffer(uint32_t setIndex, uint32_t binding,
	vk::DescriptorType descriptorType, Buffer const& buffer, vk::DeviceSize offset, vk::DeviceSize range)
{
	const vk::DescriptorBufferInfo bufferInfo{
		.buffer = *buffer.handle(),
		.offset = offset,
		.range = range
	};
	const vk::WriteDescriptorSet write{
		.dstSet = *sets_.at(setIndex),
		.dstBinding = binding,
		.dstArrayElement = 0,
		.descriptorCount = 1,
		.descriptorType = descriptorType,
		.pBufferInfo = &bufferInfo
	};
	device_.updateDescriptorSets(write, nullptr);
}
