#pragma once

#include <optional>
#include <vector>
#include <string>

#include <vulkan/vulkan_raii.hpp>

#include "swapchain.h"

class VulkanContext;

struct GraphicsPipelineConfiguration
{
	VulkanContext const& vulkanContext;
	Swapchain const& swapchain;
	vk::DescriptorSetLayout descriptorSetLayout{};
	vk::VertexInputBindingDescription vertexBinding;
	std::vector<vk::VertexInputAttributeDescription> vertexAttributes;
	std::vector<vk::PushConstantRange> pushConstantRanges;
	vk::PrimitiveTopology topology;
	std::string shader_code_path;
	std::string vertex_shader_entry_point;
	std::string fragment_shader_entry_point;
	std::string hull_shader_entry_point{};
	std::string domain_shader_entry_point{};
	vk::PipelineTessellationStateCreateInfo tessellation{};
	std::optional<vk::Rect2D> scissor;
	// Data referenced by Vulkan state pointers must outlive the pipeline and its recreations.
	vk::PipelineRasterizationStateCreateInfo rasterizer{};
	vk::PipelineMultisampleStateCreateInfo multisampling{};
	vk::PipelineDepthStencilStateCreateInfo depthStencil{};
	vk::PipelineColorBlendAttachmentState colorBlendAttachment{};
	vk::PipelineColorBlendStateCreateInfo colorBlending{};
	vk::PipelineRenderingCreateInfo renderingInfo{};
};

// Owns the pipeline layout and graphics pipeline used to draw the scene.
class GraphicsPipeline
{
public:
	explicit GraphicsPipeline(GraphicsPipelineConfiguration config);
	// Call after the device is idle and the swapchain has been recreated.
	void recreate();

	[[nodiscard]] vk::raii::Pipeline const& handle() const;
	[[nodiscard]] vk::raii::PipelineLayout const& layout() const;

private:
	vk::raii::PipelineLayout create_pipeline_layout() const;
	vk::raii::Pipeline create_graphics_pipeline() const;

	GraphicsPipelineConfiguration config_;
	vk::raii::PipelineLayout layout_;
	vk::raii::Pipeline pipeline_;
};
