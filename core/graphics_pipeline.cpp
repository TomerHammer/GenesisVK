#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "graphics_pipeline.h"

#include <vector>
#include <utility>

#include <utils.h>

#include "swapchain.h"
#include "vulkan_context.h"

GraphicsPipeline::GraphicsPipeline(VulkanContext const& vulkanContext, Swapchain const& swapchain,
	vk::raii::DescriptorSetLayout const& descriptorSetLayout,
	vk::VertexInputBindingDescription vertexBinding,
	std::vector<vk::VertexInputAttributeDescription> vertexAttributes,
	GraphicsPipelineOptions options)
	: vulkanContext_(vulkanContext), swapchain_(swapchain), vertexBinding_(vertexBinding),
	  vertexAttributes_(std::move(vertexAttributes)), options_(std::move(options))
{
	const vk::PipelineLayoutCreateInfo layoutInfo{
		.setLayoutCount = 1,
		.pSetLayouts = &*descriptorSetLayout,
		.pushConstantRangeCount = static_cast<uint32_t>(options_.pushConstantRanges.size()),
		.pPushConstantRanges = options_.pushConstantRanges.data()
	};
	layout_ = vk::raii::PipelineLayout(vulkanContext_.device(), layoutInfo);
	create_graphics_pipeline();
}

void GraphicsPipeline::recreate()
{
	pipeline_ = nullptr;
	create_graphics_pipeline();
}

vk::raii::Pipeline const& GraphicsPipeline::handle() const
{
	return pipeline_;
}

vk::raii::PipelineLayout const& GraphicsPipeline::layout() const
{
	return layout_;
}

void GraphicsPipeline::create_graphics_pipeline()
{
	const auto shaderCode = readFile("assets/spir-v/shader.spv");
	const vk::ShaderModuleCreateInfo shaderModuleInfo{
		.codeSize = shaderCode.size(),
		.pCode = reinterpret_cast<const uint32_t*>(shaderCode.data())
	};
	vk::raii::ShaderModule shaderModule(vulkanContext_.device(), shaderModuleInfo);

	const vk::PipelineShaderStageCreateInfo vertexShaderStage{
		.stage = vk::ShaderStageFlagBits::eVertex,
		.module = shaderModule,
		.pName = options_.vertexEntryPoint.c_str()
	};
	const vk::PipelineShaderStageCreateInfo fragmentShaderStage{
		.stage = vk::ShaderStageFlagBits::eFragment,
		.module = shaderModule,
		.pName = "fragMain"
	};
	const vk::PipelineShaderStageCreateInfo shaderStages[] = { vertexShaderStage, fragmentShaderStage };

	const vk::PipelineVertexInputStateCreateInfo vertexInputState{
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &vertexBinding_,
		.vertexAttributeDescriptionCount = static_cast<uint32_t>(vertexAttributes_.size()),
		.pVertexAttributeDescriptions = vertexAttributes_.data()
	};
	const vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
		.topology = options_.topology
	};

	const auto extent = swapchain_.extent();
	const vk::Viewport viewport{
		0.0f,
		static_cast<float>(extent.height),
		static_cast<float>(extent.width),
		-static_cast<float>(extent.height),
		0.0f,
		1.0f
	};
	const vk::Rect2D scissor{ {0, 0}, extent };
	const vk::PipelineViewportStateCreateInfo viewportState{
		.viewportCount = 1,
		.pViewports = &viewport,
		.scissorCount = 1,
		.pScissors = &scissor
	};

	const vk::PipelineRasterizationStateCreateInfo rasterizer{
		.depthClampEnable = VK_FALSE,
		.rasterizerDiscardEnable = VK_FALSE,
		.polygonMode = vk::PolygonMode::eFill,
		.cullMode = vk::CullModeFlagBits::eBack,
		.frontFace = vk::FrontFace::eCounterClockwise,
		.depthBiasEnable = VK_FALSE,
		.lineWidth = 1.0f
	};
	const vk::PipelineMultisampleStateCreateInfo multisampling{
		.rasterizationSamples = vk::SampleCountFlagBits::e1,
		.sampleShadingEnable = VK_FALSE
	};
	const vk::PipelineColorBlendAttachmentState colorBlendAttachment{
		.blendEnable = vk::False,
		.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
			vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
	};
	const vk::PipelineColorBlendStateCreateInfo colorBlending{
		.logicOpEnable = vk::False,
		.logicOp = vk::LogicOp::eCopy,
		.attachmentCount = 1,
		.pAttachments = &colorBlendAttachment
	};

	const auto surfaceFormat = swapchain_.surface_format();
	const vk::PipelineRenderingCreateInfo renderingInfo{
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &surfaceFormat.format
	};
	const vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> createInfoChain{
		{
			.stageCount = 2,
			.pStages = shaderStages,
			.pVertexInputState = &vertexInputState,
			.pInputAssemblyState = &inputAssembly,
			.pViewportState = &viewportState,
			.pRasterizationState = &rasterizer,
			.pMultisampleState = &multisampling,
			.pColorBlendState = &colorBlending,
			.layout = layout_,
			.renderPass = nullptr
		},
		renderingInfo
	};

	pipeline_ = vk::raii::Pipeline(vulkanContext_.device(), nullptr,
		createInfoChain.get<vk::GraphicsPipelineCreateInfo>());
}
