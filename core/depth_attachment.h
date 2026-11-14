#pragma once

#include <vulkan/vulkan_raii.hpp>

class VulkanContext;

class DepthAttachment
{
public:
	static vk::Format choose_depth_format(VulkanContext const& context);

	DepthAttachment(VulkanContext const& context, vk::Extent2D extent, vk::Format format);
	DepthAttachment(DepthAttachment&&) noexcept = default;

	[[nodiscard]] vk::Image image() const { return *image_; }
	[[nodiscard]] vk::ImageView view() const { return *view_; }

private:
	// Reverse destruction order releases the view and image before the memory.
	vk::raii::DeviceMemory memory_ = nullptr;
	vk::raii::Image image_ = nullptr;
	vk::raii::ImageView view_ = nullptr;
};
