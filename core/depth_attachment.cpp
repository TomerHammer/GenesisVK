#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "depth_attachment.h"

#include <stdexcept>

#include "vulkan_context.h"

vk::Format DepthAttachment::choose_depth_format(VulkanContext const& context)
{
	return context.find_format({vk::Format::eD32Sfloat, vk::Format::eX8D24UnormPack32, vk::Format::eD16Unorm}, vk::FormatFeatureFlagBits::eDepthStencilAttachment);
}

DepthAttachment::DepthAttachment(VulkanContext const& context, vk::Extent2D extent, vk::Format format)
{
	auto const& device = context.device();
	const vk::ImageCreateInfo imageInfo{
		.imageType = vk::ImageType::e2D,
		.format = format,
		.extent = {extent.width, extent.height, 1},
		.mipLevels = 1,
		.arrayLayers = 1,
		.samples = vk::SampleCountFlagBits::e1,
		.tiling = vk::ImageTiling::eOptimal,
		.usage = vk::ImageUsageFlagBits::eDepthStencilAttachment,
		.sharingMode = vk::SharingMode::eExclusive,
		.initialLayout = vk::ImageLayout::eUndefined
	};
	image_ = vk::raii::Image(device, imageInfo);

	const auto requirements = image_.getMemoryRequirements();
	const vk::MemoryAllocateInfo allocateInfo{
		.allocationSize = requirements.size,
		.memoryTypeIndex = find_memory_type(context.physical_device(), requirements.memoryTypeBits,
			vk::MemoryPropertyFlagBits::eDeviceLocal)
	};
	memory_ = vk::raii::DeviceMemory(device, allocateInfo);
	image_.bindMemory(*memory_, 0);

	const vk::ImageViewCreateInfo viewInfo{
		.image = *image_,
		.viewType = vk::ImageViewType::e2D,
		.format = format,
		.subresourceRange = {
			.aspectMask = vk::ImageAspectFlagBits::eDepth,
			.levelCount = 1,
			.layerCount = 1
		}
	};
	view_ = vk::raii::ImageView(device, viewInfo);
}
