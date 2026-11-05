#pragma once

#include <vector>
#include <string>

#include <vulkan/vulkan_raii.hpp>

class Swapchain;
class VulkanContext;

struct GraphicsPipelineOptions
{
	vk::PrimitiveTopology topology = vk::PrimitiveTopology::eTriangleList;
	std::string vertexEntryPoint = "vertMain";
	std::vector<vk::PushConstantRange> pushConstantRanges;
};

// Owns the pipeline layout and graphics pipeline used to draw the scene.
class GraphicsPipeline
{
public:
	GraphicsPipeline(VulkanContext const& vulkanContext, Swapchain const& swapchain,
		vk::raii::DescriptorSetLayout const& descriptorSetLayout,
		vk::VertexInputBindingDescription vertexBinding,
		std::vector<vk::VertexInputAttributeDescription> vertexAttributes,
		GraphicsPipelineOptions options = {});

	// Call after the device is idle and the swapchain has been recreated.
	void recreate();

	[[nodiscard]] vk::raii::Pipeline const& handle() const;
	[[nodiscard]] vk::raii::PipelineLayout const& layout() const;

private:
	void create_pipeline();
	void create_graphics_pipeline();

	VulkanContext const& vulkanContext_;
	Swapchain const& swapchain_;
	vk::VertexInputBindingDescription vertexBinding_;
	std::vector<vk::VertexInputAttributeDescription> vertexAttributes_;
	GraphicsPipelineOptions options_;
	vk::raii::PipelineLayout layout_ = nullptr;
	vk::raii::Pipeline pipeline_ = nullptr;
};
