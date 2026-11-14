#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "terrain.h"

#include <array>
#include <cstddef>
#include <cstring>
#include <utility>

#include <glm/gtc/matrix_transform.hpp>

#include "buffer_uploader.h"
#include "graphics_pipeline_builder.h"
#include "vulkan_context.h"

namespace
{
struct Vertex
{
	glm::vec2 pos;
	glm::vec3 color;
};

constexpr std::array<Vertex, 4> vertices{{
	{{1.0f, -1.0f}, {0.0f, 1.0f, 0.2f}},
	{{1.0f, 1.0f}, {0.0f, 1.0f, 0.2f}},
	{{-1.0f, 1.0f}, {0.0f, 1.0f, 0.2f}},
	{{-1.0f, -1.0f}, {0.0f, 1.0f, 0.2f}}
}};
constexpr std::array<uint16_t, 4> indices{0, 1, 2, 3};
constexpr uint32_t uniformBinding = 0;

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 projection;
};

GraphicsPipeline create_terrain_pipeline(VulkanContext const& vulkanContext, Swapchain const& swapchain,
	vk::DescriptorSetLayout descriptorLayout, vk::Format depthFormat)
{
	GraphicsPipelineBuilder builder(vulkanContext, swapchain, descriptorLayout);
	return builder
		.set_shader_code_path("assets/spir-v/shader.spv")
		.set_vertex_shader_entry_point("vertMain")
		.set_hull_shader_entry_point("hullMain")
		.set_domain_shader_entry_point("domainMain")
		.set_fragment_shader_entry_point("fragMain")
		.set_topology(vk::PrimitiveTopology::ePatchList)
		.set_tessellation({.patchControlPoints = 4})
		.set_vertex_binding({.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex})
		.set_vertex_attributes({
			{.location = 0, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, pos)},
			{.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, color)}
		})
		.set_rasterizer({
			.polygonMode = vk::PolygonMode::eFill,
			.cullMode = vk::CullModeFlagBits::eBack,
			.frontFace = vk::FrontFace::eCounterClockwise,
			.lineWidth = 1.0f
		})
		.set_multisampling({.rasterizationSamples = vk::SampleCountFlagBits::e1})
		.set_depth_stencil({
			.depthTestEnable = vk::True,
			.depthWriteEnable = vk::True,
			.depthCompareOp = vk::CompareOp::eLess
		})
		.set_color_blend_attachment({
			.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
				vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		})
		.set_color_blending({.logicOp = vk::LogicOp::eCopy, .attachmentCount = 1})
		.set_rendering_info({.colorAttachmentCount = 1, .depthAttachmentFormat = depthFormat})
		.build();
}
}

Terrain::Terrain(VulkanContext const& vulkanContext, Swapchain const& swapchain,
	uint32_t framesInFlight, vk::Format depthFormat)
	: vertexBuffer_(BufferUploader::upload(vulkanContext, vertices.data(), sizeof(Vertex) * vertices.size(),
		  vk::BufferUsageFlagBits::eVertexBuffer)),
	  indexBuffer_(BufferUploader::upload(vulkanContext, indices.data(), sizeof(uint16_t) * indices.size(),
		  vk::BufferUsageFlagBits::eIndexBuffer)),
	  descriptors_(vulkanContext,
		  {{.binding = uniformBinding, .descriptorType = vk::DescriptorType::eUniformBuffer, .descriptorCount = 1,
			  .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eTessellationEvaluation}},
		  {{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = framesInFlight}}, framesInFlight),
	  pipeline_(create_terrain_pipeline(vulkanContext, swapchain, *descriptors_.layout(), depthFormat))
{
	frameUniforms_.reserve(framesInFlight);
	for (uint32_t i = 0; i < framesInFlight; ++i)
	{
		constexpr vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
		Buffer buffer(vulkanContext.device(), vulkanContext.physical_device(), bufferSize,
			vk::BufferUsageFlagBits::eUniformBuffer,
			vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
		void* mapped = buffer.map(0, bufferSize);
		frameUniforms_.push_back({std::move(buffer), mapped});
		descriptors_.write_buffer(i, uniformBinding, vk::DescriptorType::eUniformBuffer,
			frameUniforms_.back().buffer, 0, bufferSize);
	}
}

void Terrain::record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame)
{
	const UniformBufferObject ubo{
		glm::scale(glm::mat4(1.0f), glm::vec3(256.0f)),
		frame.view,
		frame.projection
	};
	std::memcpy(frameUniforms_.at(frame.frameIndex).mapped, &ubo, sizeof(ubo));

	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline_.handle());
	commandBuffer.bindVertexBuffers(0, *vertexBuffer_.handle(), {0});
	commandBuffer.bindIndexBuffer(*indexBuffer_.handle(), 0, vk::IndexType::eUint16);
	commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline_.layout(), 0,
		*descriptors_.set(frame.frameIndex), nullptr);
	commandBuffer.drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
}

void Terrain::recreate_pipeline()
{
	pipeline_.recreate();
}
