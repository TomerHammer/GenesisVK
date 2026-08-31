#pragma once

#include <array>
#include <vulkan/vulkan_core.h>

inline constexpr std::array<const char*, 2> DEFAULT_RENDER_DEVICE_REQUIRED_EXT{
	VK_KHR_SWAPCHAIN_EXTENSION_NAME,
	VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME
};
