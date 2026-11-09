#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "graphics_pipeline_builder.h"

#include <utility>

GraphicsPipelineBuilder::GraphicsPipelineBuilder(VulkanContext const& vulkanContext, Swapchain const& swapchain, vk::raii::DescriptorSetLayout const& descriptorSetLayout)
	: config_{
		.vulkanContext = vulkanContext,
		.swapchain = swapchain,
		.descriptorSetLayout = descriptorSetLayout,
		.topology = vk::PrimitiveTopology::eTriangleList,
		.shader_code_path = "assets/spir-v/shader.spv",
		.vertex_shader_entry_point = "vertMain",
		.fragment_shader_entry_point = "fragMain",
		.rasterizer = {
			.polygonMode = vk::PolygonMode::eFill,
			.cullMode = vk::CullModeFlagBits::eBack,
			.frontFace = vk::FrontFace::eCounterClockwise,
			.lineWidth = 1.0f
		},
		.multisampling = {.rasterizationSamples = vk::SampleCountFlagBits::e1},
		.colorBlendAttachment = {
			.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
				vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		},
		.colorBlending = {.logicOp = vk::LogicOp::eCopy, .attachmentCount = 1},
		.renderingInfo = {.colorAttachmentCount = 1}
	}
{
}

GraphicsPipelineBuilder::~GraphicsPipelineBuilder() = default;

GraphicsPipeline GraphicsPipelineBuilder::build()
{
	return GraphicsPipeline(config_);
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_vertex_binding(vk::VertexInputBindingDescription vertexBinding)
{
	config_.vertexBinding = vertexBinding;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_vertex_attributes(std::vector<vk::VertexInputAttributeDescription> vertexAttributes)
{
	config_.vertexAttributes = std::move(vertexAttributes);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_push_constant_ranges(std::vector<vk::PushConstantRange> pushConstantRanges)
{
	config_.pushConstantRanges = std::move(pushConstantRanges);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_topology(vk::PrimitiveTopology topology)
{
	config_.topology = topology;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_shader_code_path(std::string shader_code_path)
{
	config_.shader_code_path = std::move(shader_code_path);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_vertex_shader_entry_point(std::string vertex_shader_entry_point)
{
	config_.vertex_shader_entry_point = std::move(vertex_shader_entry_point);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_fragment_shader_entry_point(std::string fragment_shader_entry_point)
{
	config_.fragment_shader_entry_point = std::move(fragment_shader_entry_point);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_hull_shader_entry_point(std::string hull_shader_entry_point)
{
	config_.hull_shader_entry_point = std::move(hull_shader_entry_point);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_domain_shader_entry_point(std::string domain_shader_entry_point)
{
	config_.domain_shader_entry_point = std::move(domain_shader_entry_point);
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_scissor(vk::Rect2D scissor)
{
	config_.scissor = scissor;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_rasterizer(vk::PipelineRasterizationStateCreateInfo rasterizer)
{
	config_.rasterizer = rasterizer;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_multisampling(vk::PipelineMultisampleStateCreateInfo multisampling)
{
	config_.multisampling = multisampling;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_color_blend_attachment(vk::PipelineColorBlendAttachmentState colorBlendAttachment)
{
	config_.colorBlendAttachment = colorBlendAttachment;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_color_blending(vk::PipelineColorBlendStateCreateInfo colorBlending)
{
	config_.colorBlending = colorBlending;
	return *this;
}

GraphicsPipelineBuilder& GraphicsPipelineBuilder::set_rendering_info(vk::PipelineRenderingCreateInfo renderingInfo)
{
	config_.renderingInfo = renderingInfo;
	return *this;
}
