#pragma once
#include "graphics_pipeline.h"

class GraphicsPipelineBuilder
{
public:
    GraphicsPipelineBuilder(VulkanContext const& vulkanContext, Swapchain const& swapchain,
        vk::DescriptorSetLayout descriptorSetLayout = {});
    ~GraphicsPipelineBuilder();
    
    
    GraphicsPipelineBuilder& set_vertex_binding(vk::VertexInputBindingDescription vertexBinding);
    GraphicsPipelineBuilder& set_vertex_attributes(std::vector<vk::VertexInputAttributeDescription> vertexAttributes);
    GraphicsPipelineBuilder& set_push_constant_ranges(std::vector<vk::PushConstantRange> pushConstantRanges);
    GraphicsPipelineBuilder& set_topology(vk::PrimitiveTopology topology);
    GraphicsPipelineBuilder& set_shader_code_path(std::string shader_code_path);
    GraphicsPipelineBuilder& set_vertex_shader_entry_point(std::string vertex_shader_entry_point);
    GraphicsPipelineBuilder& set_fragment_shader_entry_point(std::string fragment_shader_entry_point);
    GraphicsPipelineBuilder& set_hull_shader_entry_point(std::string hull_shader_entry_point);
    GraphicsPipelineBuilder& set_domain_shader_entry_point(std::string domain_shader_entry_point);
	GraphicsPipelineBuilder& set_tessellation(vk::PipelineTessellationStateCreateInfo tessellation);
    GraphicsPipelineBuilder& set_scissor(vk::Rect2D scissor);
    GraphicsPipelineBuilder& set_rasterizer(vk::PipelineRasterizationStateCreateInfo rasterizer);
    GraphicsPipelineBuilder& set_multisampling(vk::PipelineMultisampleStateCreateInfo multisampling);
    GraphicsPipelineBuilder& set_depth_stencil(vk::PipelineDepthStencilStateCreateInfo depthStencil);
    GraphicsPipelineBuilder& set_color_blend_attachment(vk::PipelineColorBlendAttachmentState colorBlendAttachment);
    GraphicsPipelineBuilder& set_color_blending(vk::PipelineColorBlendStateCreateInfo colorBlending);
    GraphicsPipelineBuilder& set_rendering_info(vk::PipelineRenderingCreateInfo renderingInfo);
    GraphicsPipeline build();

private:
	GraphicsPipelineConfiguration config_;

};
