#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "swapchain.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "vulkan_context.h"
#include "window.h"

Swapchain::Swapchain(VulkanContext const& vulkanContext, Window const& window, vk::raii::SurfaceKHR const& surface)
	: vulkanContext_(vulkanContext), window_(window), surface_(surface)
{
	create();
}

bool Swapchain::recreate()
{
	int width = 0;
	int height = 0;
	window_.getFramebufferSize(width, height);
	while ((width == 0 || height == 0) && !window_.should_close())
	{
		window_.wait();
		window_.getFramebufferSize(width, height);
	}

	if (window_.should_close())
	{
		return false;
	}

	vulkanContext_.device().waitIdle();
	imageViews_.clear();
	images_.clear();
	handle_ = nullptr;
	create();
	return true;
}

void Swapchain::create()
{
	const auto surface = static_cast<vk::SurfaceKHR>(*surface_);
	const auto capabilities = vulkanContext_.physical_device().getSurfaceCapabilitiesKHR(surface);
	extent_ = choose_extent(capabilities);
	surfaceFormat_ = choose_surface_format(vulkanContext_.physical_device().getSurfaceFormatsKHR(surface));
	const auto presentMode = choose_present_mode(vulkanContext_.physical_device().getSurfacePresentModesKHR(surface));
	minImageCount_ = choose_min_image_count(capabilities);

	vk::SwapchainCreateInfoKHR createInfo{
		.surface = surface,
		.minImageCount = minImageCount_,
		.imageFormat = surfaceFormat_.format,
		.imageColorSpace = surfaceFormat_.colorSpace,
		.imageExtent = extent_,
		.imageArrayLayers = 1,
		.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
		.imageSharingMode = vk::SharingMode::eExclusive,
		.preTransform = capabilities.currentTransform,
		.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
		.presentMode = presentMode,
		.clipped = VK_TRUE,
		.oldSwapchain = nullptr
	};

	handle_ = vk::raii::SwapchainKHR(vulkanContext_.device(), createInfo);
	images_ = handle_.getImages();
	create_image_views();
}

void Swapchain::create_image_views()
{
	vk::ImageViewCreateInfo createInfo{
		.viewType = vk::ImageViewType::e2D,
		.format = surfaceFormat_.format,
		.subresourceRange = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1
		}
	};

	imageViews_.reserve(images_.size());
	for (auto image : images_)
	{
		createInfo.image = image;
		imageViews_.emplace_back(vulkanContext_.device(), createInfo);
	}
}

uint32_t Swapchain::choose_min_image_count(vk::SurfaceCapabilitiesKHR const& capabilities) const
{
	uint32_t imageCount = std::max(3u, capabilities.minImageCount);
	if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount)
	{
		imageCount = capabilities.maxImageCount;
	}
	return imageCount;
}

vk::Extent2D Swapchain::choose_extent(vk::SurfaceCapabilitiesKHR const& capabilities) const
{
	if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
	{
		return capabilities.currentExtent;
	}

	int width = 0;
	int height = 0;
	window_.getFramebufferSize(width, height);
	return {
		std::clamp(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
		std::clamp(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
	};
}

vk::PresentModeKHR Swapchain::choose_present_mode(std::vector<vk::PresentModeKHR> const& availableModes) const
{
	for (auto mode : availableModes)
	{
		if (mode == vk::PresentModeKHR::eMailbox)
		{
			return mode;
		}
	}
	return vk::PresentModeKHR::eFifo;
}

vk::SurfaceFormatKHR Swapchain::choose_surface_format(std::vector<vk::SurfaceFormatKHR> const& availableFormats) const
{
	if (availableFormats.empty())
	{
		throw std::runtime_error("Surface reports no supported swapchain formats.");
	}

	for (const auto& format : availableFormats)
	{
		if (format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear)
		{
			return format;
		}
	}
	return availableFormats.front();
}

vk::raii::SwapchainKHR const& Swapchain::handle() const
{
	return handle_;
}

std::vector<vk::Image> const& Swapchain::images() const
{
	return images_;
}

std::vector<vk::raii::ImageView> const& Swapchain::image_views() const
{
	return imageViews_;
}

vk::SurfaceFormatKHR Swapchain::surface_format() const
{
	return surfaceFormat_;
}

vk::Extent2D Swapchain::extent() const
{
	return extent_;
}
