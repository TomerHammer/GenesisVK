#pragma once

#include <cstdint>
#include <vector>

#include <vulkan/vulkan_raii.hpp>

class Window;

uint32_t find_memory_type(vk::raii::PhysicalDevice const& physicalDevice,
	uint32_t typeFilter, vk::MemoryPropertyFlags properties);

class VulkanContext
{
public:
	void createInstance(Window const& window);
	void pickPhysicalDevice(vk::raii::SurfaceKHR const& surface);
	void createLogicalDevice(vk::raii::SurfaceKHR const& surface);
	void createCommandPool();

	[[nodiscard]] vk::raii::Context const& context() const;
	[[nodiscard]] vk::raii::Instance& instance();
	[[nodiscard]] vk::raii::Instance const& instance() const;
	[[nodiscard]] vk::raii::PhysicalDevice const& physical_device() const;
	[[nodiscard]] vk::raii::Device const& device() const;
	[[nodiscard]] vk::raii::Queue const& graphics_queue() const;
	[[nodiscard]] uint32_t graphics_queue_family_index() const;
	[[nodiscard]] vk::raii::CommandPool const& command_pool() const;
	[[nodiscard]] vk::Format find_format(const std::vector<vk::Format>& formats, vk::FormatFeatureFlags features) const;
	void print_physical_device_properties() const;
private:
	bool isDeviceSuitable(vk::raii::PhysicalDevice const& physicalDevice, vk::raii::SurfaceKHR const& surface) const;
	void checkSupportedValidationLayers(std::vector<const char*> requiredLayers) const;
	std::vector<const char*> getRequiredValidationLayers() const;
	std::vector<const char*> getRequiredInstanceExtensions(Window const& window) const;
	void checkSupportedExtensions(std::vector<const char*> requiredExtensions) const;
	void listExtensions() const;

	vk::raii::Context context_;
	vk::raii::Instance instance_ = nullptr;
	vk::raii::PhysicalDevice physicalDevice_ = nullptr;
	vk::raii::Device device_ = nullptr;
	vk::raii::Queue graphicsQueue_ = nullptr;
	uint32_t graphicsIndex_ = 0;
	vk::raii::CommandPool commandPool_ = nullptr;
};
