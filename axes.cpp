#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "axes.h"

#include <cstddef>
#include <imgui.h>

#include "buffer_uploader.h"
#include "graphics_pipeline_builder.h"

namespace
{
struct AxisVertex
{
	glm::vec3 pos;
	glm::vec3 color;

	static vk::VertexInputBindingDescription getBindingDescription()
	{
		return {.binding = 0, .stride = sizeof(AxisVertex), .inputRate = vk::VertexInputRate::eVertex};
	}

	static std::vector<vk::VertexInputAttributeDescription> getAttributeDescriptions()
	{
		return {
			{.location = 0, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(AxisVertex, pos)},
			{.location = 1, .binding = 0, .format = vk::Format::eR32G32B32Sfloat, .offset = offsetof(AxisVertex, color)}
		};
	}
};

// World unit axes: X red, Y green, Z blue (our world is Z-up).
const std::vector<AxisVertex> axisVertices = {
	{{0.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
	{{1.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f}},
	{{0.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
	{{0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f}},
	{{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 1.0f}},
	{{0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f}}
};

struct OverlayPushConstants
{
	// Explicit padded columns avoid CPU/shader float3x3 packing differences.
	glm::vec4 worldXInCameraSpace;
	glm::vec4 worldYInCameraSpace;
	glm::vec4 worldZInCameraSpace;
	float framebufferWidth;
	float framebufferHeight;
	float line_length;
};
static_assert(offsetof(OverlayPushConstants, worldYInCameraSpace) == 16);
static_assert(offsetof(OverlayPushConstants, worldZInCameraSpace) == 32);
static_assert(offsetof(OverlayPushConstants, framebufferWidth) == 48);
static_assert(offsetof(OverlayPushConstants, framebufferHeight) == 52);
static_assert(offsetof(OverlayPushConstants, line_length) == 56);
static_assert(sizeof(OverlayPushConstants) == 60);

GraphicsPipeline create_axes_pipeline(VulkanContext const& vulkanContext, Swapchain const& swapchain,
	vk::Format depthFormat)
{
	GraphicsPipelineBuilder builder(vulkanContext, swapchain);
	return builder
		.set_shader_code_path("assets/spir-v/shader.spv")
		.set_vertex_shader_entry_point("overlayVertMain")
		.set_fragment_shader_entry_point("fragMain")
		.set_vertex_binding(AxisVertex::getBindingDescription())
		.set_vertex_attributes(AxisVertex::getAttributeDescriptions())
		.set_topology(vk::PrimitiveTopology::eLineList)
		.set_push_constant_ranges({{
			.stageFlags = vk::ShaderStageFlagBits::eVertex,
			.offset = 0,
			.size = sizeof(OverlayPushConstants)
		}})
		.set_rasterizer({
			.polygonMode = vk::PolygonMode::eFill,
			.cullMode = vk::CullModeFlagBits::eBack,
			.frontFace = vk::FrontFace::eCounterClockwise,
			.lineWidth = 1.0f
		})
		.set_multisampling({.rasterizationSamples = vk::SampleCountFlagBits::e1})
		.set_depth_stencil({.depthTestEnable = vk::False, .depthWriteEnable = vk::False})
		.set_color_blend_attachment({
			.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
				vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		})
		.set_color_blending({.logicOp = vk::LogicOp::eCopy, .attachmentCount = 1})
		.set_rendering_info({.colorAttachmentCount = 1, .depthAttachmentFormat = depthFormat})
		.build();
}
}

Axes::Axes(VulkanContext const& vulkanContext, Swapchain const& swapchain, vk::Format depthFormat)
	:IGui("Axes"), vertexBuffer_(BufferUploader::upload(vulkanContext, axisVertices.data(),
		  sizeof(AxisVertex) * axisVertices.size(), vk::BufferUsageFlagBits::eVertexBuffer)),
	  pipeline_(create_axes_pipeline(vulkanContext, swapchain, depthFormat))
{
}

void Axes::record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame)
{
	commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, pipeline_.handle());
	commandBuffer.bindVertexBuffers(0, *vertexBuffer_.handle(), {0});
	// The overlay uses only camera rotation, with no translation or perspective.
	const glm::mat3 rotation(frame.view);
	const OverlayPushConstants overlay{
		glm::vec4(rotation[0], 0.0f), glm::vec4(rotation[1], 0.0f), glm::vec4(rotation[2], 0.0f),
		static_cast<float>(frame.extent.width), static_cast<float>(frame.extent.height), line_length_};
	commandBuffer.pushConstants<OverlayPushConstants>(pipeline_.layout(),
		vk::ShaderStageFlagBits::eVertex, 0, overlay);
	commandBuffer.draw(static_cast<uint32_t>(axisVertices.size()), 1, 0, 0);
}

void Axes::recreate_pipeline()
{
	pipeline_.recreate();
}

void Axes::draw_controls()
{
	bool visible = is_visible();
	if (ImGui::Checkbox("Visible", &visible))
	{
		set_visible(visible);
	}
	ImGui::SliderFloat("Line length", &line_length_, 0.1f, 10.0f, "%.1fx", ImGuiSliderFlags_AlwaysClamp);
}
