#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "terrain.h"

#include <array>
#include <bit>
#include <cstddef>
#include <cstring>
#include <string>
#include <utility>
#include <glm/ext/matrix_transform.hpp>
#include <imgui.h>

#include "buffer_uploader.h"
#include "graphics_pipeline_builder.h"
#include "scene_colors.h"
#include "vulkan_context.h"

namespace
{
struct Vertex
{
	glm::vec2 pos;
	glm::vec3 color;
};

constexpr uint32_t patchControlPoints = 4;
constexpr uint32_t uniformBinding = 0;
constexpr float fogStartFraction = 0.70f;
constexpr float fogEndFraction = 0.94f;

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 projection;
	alignas(16) glm::vec2 cameraXY;
	alignas(16) glm::vec4 fogColor;
	float fogStart;
	float fogEnd;
	float featureSize;
	float heightScale;
};

GraphicsPipeline create_terrain_pipeline(VulkanContext const& vulkanContext, Swapchain const& swapchain,
	vk::DescriptorSetLayout descriptorLayout, vk::Format depthFormat, vk::PolygonMode polygonMode)
{
	GraphicsPipelineBuilder builder(vulkanContext, swapchain, descriptorLayout);
	return builder
		.set_shader_code_path("assets/spir-v/shader.spv")
		.set_vertex_shader_entry_point("vertMain")
		.set_hull_shader_entry_point("hullMain")
		.set_domain_shader_entry_point("domainMain")
		.set_fragment_shader_entry_point("terrainFragMain")
		.set_topology(vk::PrimitiveTopology::ePatchList)
		.set_tessellation({.patchControlPoints = patchControlPoints})
		.set_vertex_binding({.binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex})
		.set_vertex_attributes({
			{.location = 0, .binding = 0, .format = vk::Format::eR32G32Sfloat, .offset = offsetof(Vertex, pos)},
			{.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(Vertex, color)}
		})
		.set_rasterizer({
			.polygonMode = polygonMode,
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
	: IGui("Terrain"),
	  vulkanContext_(vulkanContext),
	  vertexBuffer_(upload_chunk_data(chunk_)),
	  descriptors_(vulkanContext,
		  {{.binding = uniformBinding, .descriptorType = vk::DescriptorType::eUniformBuffer, .descriptorCount = 1,
			  .stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eTessellationEvaluation |
				  vk::ShaderStageFlagBits::eFragment}},
		  {{.type = vk::DescriptorType::eUniformBuffer, .descriptorCount = framesInFlight}}, framesInFlight),
	  pipeline_(create_terrain_pipeline(vulkanContext, swapchain, *descriptors_.layout(), depthFormat,
		  vk::PolygonMode::eFill))
{
	if (vulkanContext.physical_device().getFeatures().fillModeNonSolid)
	{
		wireframePipeline_.emplace(create_terrain_pipeline(vulkanContext, swapchain, *descriptors_.layout(),
			depthFormat, vk::PolygonMode::eLine));
	}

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
	// The terrain is centered on the camera's XY position, so the terrain is updating with the camera, creating the illusion of an endless landscape.
	const glm::vec3 chunkCenter{frame.cameraPosition.x, frame.cameraPosition.y, 0.0f};
	const float halfSide = chunk_.sideLength * 0.5f;
	const UniformBufferObject ubo{
		glm::translate(glm::mat4(1.0f), chunkCenter),
		frame.view,
		frame.projection,
		{frame.cameraPosition.x, frame.cameraPosition.y},
		sceneBackgroundColor,
		halfSide * fogStartFraction,
		halfSide * fogEndFraction,
		feature_size(),
		height_scale()
	};
	std::memcpy(frameUniforms_.at(frame.frameIndex).mapped, &ubo, sizeof(ubo));

	const auto& pipeline = wireframeEnabled_ ? *wireframePipeline_ : pipeline_;
	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline.handle());
	commandBuffer.bindVertexBuffers(0, *vertexBuffer_.handle(), {0});
	commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics, pipeline.layout(), 0,
		*descriptors_.set(frame.frameIndex), nullptr);
	commandBuffer.draw(chunk_.patchesPerSide * chunk_.patchesPerSide * patchControlPoints, 1, 0, 0);
}

void Terrain::recreate_pipeline()
{
	pipeline_.recreate();
	if (wireframePipeline_)
	{
		wireframePipeline_->recreate();
	}
}

Buffer Terrain::upload_chunk_data(TerrainChunk const& chunk) const
{
	const uint32_t chunkVertexCount = chunk.patchesPerSide * chunk.patchesPerSide * patchControlPoints;
	std::vector<Vertex> vertices(chunkVertexCount);
	const float patchSide = chunk.sideLength / chunk.patchesPerSide;
	const float minXY = -chunk.sideLength / 2.0f;
	const glm::vec3 color{0.0f, 1.0f, 0.2f};
	size_t vertexIndex = 0;
	for (uint32_t y = 0; y < chunk.patchesPerSide; ++y)
	{
		for (uint32_t x = 0; x < chunk.patchesPerSide; ++x)
		{
			const float left = minXY + x * patchSide;
			const float right = minXY + (x + 1) * patchSide;
			const float bottom = minXY + y * patchSide;
			const float top = minXY + (y + 1) * patchSide;
			// Preserve the control-point order expected by domainMain.
			vertices[vertexIndex++] = {{right, bottom}, color};
			vertices[vertexIndex++] = {{right, top}, color};
			vertices[vertexIndex++] = {{left, top}, color};
			vertices[vertexIndex++] = {{left, bottom}, color};
		}
	}

	return BufferUploader::upload(vulkanContext_, vertices.data(), vertices.size() * sizeof(Vertex),
		vk::BufferUsageFlagBits::eVertexBuffer);
}

void Terrain::draw_controls()
{
	bool visible = is_visible();
	if (ImGui::Checkbox("Visible", &visible))
	{
		set_visible(visible);
	}
	ImGui::BeginDisabled(!wireframePipeline_.has_value());
	ImGui::Checkbox("Wireframe", &wireframeEnabled_);
	ImGui::EndDisabled();
	if (!wireframePipeline_)
	{
		ImGui::TextUnformatted("Wireframe is unavailable on this device.");
	}
	TerrainChunk nextChunk = chunk_;
	int patchesExponent = static_cast<int>(std::bit_width(chunk_.patchesPerSide) - 1);
	const auto patchesLabel = std::to_string(chunk_.patchesPerSide);
	const bool patchesChanged = ImGui::SliderInt("Patches per side", &patchesExponent,
		0, 6, patchesLabel.c_str(), ImGuiSliderFlags_AlwaysClamp | ImGuiSliderFlags_NoInput);
	nextChunk.patchesPerSide = 1u << patchesExponent;
	const bool sideLengthChanged = ImGui::SliderFloat("Side length", &nextChunk.sideLength,
		1.0f, 2048.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	if (patchesChanged || sideLengthChanged)
	{
		// Upload waits for the graphics queue, so earlier draws finish before the old buffer is released.
		auto nextVertexBuffer = upload_chunk_data(nextChunk);
		vertexBuffer_ = std::move(nextVertexBuffer);
		chunk_ = nextChunk;
	}

	ImGui::SliderFloat("Feature size", &feature_size_, 32.0f, 512.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
	ImGui::SliderFloat("Height scale", &height_scale_, 0.0f, 64.0f, "%.1f", ImGuiSliderFlags_AlwaysClamp);
}
