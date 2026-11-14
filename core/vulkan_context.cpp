#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "vulkan_context.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <string>

#include "defines.h"
#include "utils.h"
#include "window.h"

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif


void VulkanContext::createInstance(Window const& window)
{
	vk::ApplicationInfo appInfo{
		.pApplicationName = "GenesisVK",
		.applicationVersion = VK_MAKE_VERSION(1, 0, 0),
		.pEngineName = "No Engine",
		.engineVersion = VK_MAKE_VERSION(1, 0, 0),
		.apiVersion = vk::ApiVersion14
	};

	auto requiredExtensions = getRequiredInstanceExtensions(window);
	checkSupportedExtensions(requiredExtensions);

	auto requiredLayers = getRequiredValidationLayers();
	checkSupportedValidationLayers(requiredLayers);

	vk::InstanceCreateInfo createInfo{
		.pApplicationInfo = &appInfo,
		.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size()),
		.ppEnabledLayerNames = requiredLayers.data(),
		.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size()),
		.ppEnabledExtensionNames = requiredExtensions.data()
	};

	listExtensions();

	instance_ = vk::raii::Instance(context_, createInfo);
}

void VulkanContext::pickPhysicalDevice(vk::raii::SurfaceKHR const& surface)
{
	std::vector<vk::raii::PhysicalDevice> physicalDevices = instance_.enumeratePhysicalDevices();
	for (const auto& physicalDevice : physicalDevices)
	{
		if (isDeviceSuitable(physicalDevice, surface))
		{
			physicalDevice_ = physicalDevice;
			return;
		}
	}
	throw std::runtime_error("No suitable physical device found.");
}

void VulkanContext::createLogicalDevice(vk::raii::SurfaceKHR const& surface)
{
	std::vector<vk::QueueFamilyProperties> queueFamilies = physicalDevice_.getQueueFamilyProperties();

	uint32_t graphicsIndex = std::numeric_limits<uint32_t>::max();
	for (uint32_t i = 0; i < queueFamilies.size(); ++i)
	{
		bool supportsGraphics = (queueFamilies[i].queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0);
		bool supportsPresent = physicalDevice_.getSurfaceSupportKHR(i, static_cast<vk::SurfaceKHR>(*surface));

		if (supportsGraphics && supportsPresent)
		{
			graphicsIndex = i;
			break;
		}
	}

	if (graphicsIndex == std::numeric_limits<uint32_t>::max())
	{
		throw std::runtime_error("Could not find a queue family that supports both graphics and present.");
	}

	float queuePriority = 1.0f;
	vk::DeviceQueueCreateInfo deviceQueueCreateInfo{
		.queueFamilyIndex = graphicsIndex,
		.queueCount = 1,
		.pQueuePriorities = &queuePriority
	};

	vk::StructureChain<vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceVulkan13Features,
		vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT> featureChain{
		{ .features{
			.tessellationShader = VK_TRUE,
			.fillModeNonSolid = physicalDevice_.getFeatures().fillModeNonSolid
		} },
		{ .shaderDrawParameters = VK_TRUE },
		{ .synchronization2 = VK_TRUE, .dynamicRendering = VK_TRUE },
		{ .extendedDynamicState = VK_TRUE }
	};

	std::vector<const char*> requiredDeviceExtensions(
		DEFAULT_RENDER_DEVICE_REQUIRED_EXT.begin(),
		DEFAULT_RENDER_DEVICE_REQUIRED_EXT.end());

	vk::DeviceCreateInfo deviceCreateInfo{
		.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>(),
		.queueCreateInfoCount = 1,
		.pQueueCreateInfos = &deviceQueueCreateInfo,
		.enabledExtensionCount = static_cast<uint32_t>(requiredDeviceExtensions.size()),
		.ppEnabledExtensionNames = requiredDeviceExtensions.data()
	};

	device_ = vk::raii::Device(physicalDevice_, deviceCreateInfo);
	graphicsIndex_ = graphicsIndex;
	graphicsQueue_ = vk::raii::Queue(device_, graphicsIndex, 0);
}

void VulkanContext::createCommandPool()
{
	vk::CommandPoolCreateInfo poolCreateInfo{
		.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer,
		.queueFamilyIndex = graphicsIndex_
	};

	commandPool_ = vk::raii::CommandPool(device_, poolCreateInfo);
}

bool VulkanContext::isDeviceSuitable(vk::raii::PhysicalDevice const& physicalDevice, vk::raii::SurfaceKHR const& surface) const
{
	std::vector<const char*> requiredDeviceExtensions(
		DEFAULT_RENDER_DEVICE_REQUIRED_EXT.begin(),
		DEFAULT_RENDER_DEVICE_REQUIRED_EXT.end()
	);

	bool supportsVulkan1_3 = physicalDevice.getProperties().apiVersion >= vk::ApiVersion13;

	auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();
	bool supportsSynchronization2 = supportsVulkan1_3 || std::ranges::any_of(availableDeviceExtensions, [](const vk::ExtensionProperties& availableExtension)
		{
			return strcmp(availableExtension.extensionName, VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME) == 0;
		});

	auto queueFamilies = physicalDevice.getQueueFamilyProperties();
	bool supportsGraphics = std::ranges::any_of(queueFamilies, [](const auto& qfp)
		{
			return (qfp.queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0);
		});

	bool supportsPresent = false;
	for (uint32_t i = 0; i < queueFamilies.size(); ++i)
	{
		if ((queueFamilies[i].queueFlags & vk::QueueFlagBits::eGraphics) != static_cast<vk::QueueFlags>(0) &&
			physicalDevice.getSurfaceSupportKHR(i, static_cast<vk::SurfaceKHR>(*surface)))
		{
			supportsPresent = true;
			break;
		}
	}

	bool supportsAllRequiredExtensions = std::ranges::all_of(requiredDeviceExtensions, [&availableDeviceExtensions](const char* requiredExtension)
		{
			return std::ranges::any_of(availableDeviceExtensions, [requiredExtension](const vk::ExtensionProperties& availableExtension)
				{
					return strcmp(availableExtension.extensionName, requiredExtension) == 0;
				});
		});

	auto features = physicalDevice.template getFeatures2<vk::PhysicalDeviceFeatures2, vk::PhysicalDeviceVulkan11Features, vk::PhysicalDeviceVulkan13Features, vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT, vk::PhysicalDeviceSynchronization2Features>();
	bool supportsRequiredFeatures = features.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters &&
		features.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering &&
		features.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState &&
		features.get<vk::PhysicalDeviceSynchronization2Features>().synchronization2 &&
		features.get<vk::PhysicalDeviceFeatures2>().features.tessellationShader;

	return supportsVulkan1_3 && supportsGraphics && supportsSynchronization2 && supportsAllRequiredExtensions && supportsRequiredFeatures && supportsPresent;
}

void VulkanContext::checkSupportedValidationLayers(std::vector<const char*> requiredLayers) const
{
	if (!enableValidationLayers)
	{
		return;
	}

	auto layerProperties = context_.enumerateInstanceLayerProperties();
	auto unsupportedLayerIt = std::ranges::find_if(requiredLayers, [&layerProperties](const char* layerName)
		{
			return std::ranges::none_of(layerProperties, [layerName](const vk::LayerProperties& layerProperty)
				{return strcmp(layerProperty.layerName, layerName) == 0;});
		});
	if (unsupportedLayerIt != requiredLayers.end())
	{
		throw std::runtime_error("Unsupported validation layer: " + std::string(*unsupportedLayerIt));
	}
}

std::vector<const char*> VulkanContext::getRequiredValidationLayers() const
{
	auto configLayers = loadLayersFromConfiguration();
	std::vector<const char*> layers = { "VK_LAYER_KHRONOS_validation" };

	if (enableValidationLayers) {
		layers.insert(layers.end(), configLayers.begin(), configLayers.end());
	}
	return layers;
}

std::vector<const char*> VulkanContext::getRequiredInstanceExtensions(Window const& window) const
{
	auto windowRequiredExtensions = window.get_required_extensions();
	std::vector<const char*> requiredExtensions(windowRequiredExtensions.second,
		windowRequiredExtensions.second + windowRequiredExtensions.first);

	return requiredExtensions;
}

void VulkanContext::checkSupportedExtensions(std::vector<const char*> requiredExtensions) const
{
	auto extensionProperties = context_.enumerateInstanceExtensionProperties();
	auto unsupportedExtensionIt = std::ranges::find_if(requiredExtensions,
		[&extensionProperties](const char* requiredExtension) {
			return std::ranges::none_of(extensionProperties,
				[requiredExtension](const vk::ExtensionProperties& extensionProperty) {
					return strcmp(extensionProperty.extensionName, requiredExtension) == 0;
				});
		});
	if (unsupportedExtensionIt != requiredExtensions.end())
	{
		throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedExtensionIt));
	}
}

void VulkanContext::listExtensions() const
{
	auto extensions = context_.enumerateInstanceExtensionProperties();

	std::cout << "Available Extensions:" << "\n";

	for (const auto& extension : extensions)
	{
		std::cout << "\t" << extension.extensionName << "\n";
	}
}

vk::raii::Context const& VulkanContext::context() const
{
	return context_;
}

vk::raii::Instance& VulkanContext::instance()
{
	return instance_;
}

vk::raii::Instance const& VulkanContext::instance() const
{
	return instance_;
}

vk::raii::PhysicalDevice const& VulkanContext::physical_device() const
{
	return physicalDevice_;
}

vk::raii::Device const& VulkanContext::device() const
{
	return device_;
}

vk::raii::Queue const& VulkanContext::graphics_queue() const
{
	return graphicsQueue_;
}

uint32_t VulkanContext::graphics_queue_family_index() const
{
	return graphicsIndex_;
}

vk::raii::CommandPool const& VulkanContext::command_pool() const
{
	return commandPool_;
}

uint32_t find_memory_type(vk::raii::PhysicalDevice const& physicalDevice,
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
	throw std::runtime_error("Failed to find suitable Vulkan memory type");
}

vk::Format VulkanContext::find_format(const std::vector<vk::Format>& formats, vk::FormatFeatureFlags features) const
{
	for (const auto& format : formats)
	{
		const auto properties = physicalDevice_.getFormatProperties(format);
		if ((properties.optimalTilingFeatures & features) == features)
		{
			return format;
		}
	}
	throw std::runtime_error("Failed to find suitable Vulkan format");
}
void VulkanContext::print_physical_device_properties() const
{
	std::cout << "Physical Device Properties:" << "\n";
	vk::PhysicalDeviceProperties properties = physicalDevice_.getProperties();
	std::cout << "\t API Version: " << properties.apiVersion << "\n";
	std::cout << "\t Driver Version: " << properties.driverVersion << "\n";
	std::cout << "\t Vendor ID: " << properties.vendorID << "\n";
	std::cout << "\t Device ID: " << properties.deviceID << "\n";
	std::cout << "\t Device Name: " << properties.deviceName << "\n";
}
