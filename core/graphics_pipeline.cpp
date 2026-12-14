#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS

#include "graphics_pipeline.h"

#include <filesystem>
#include <string>
#include <vector>
#include <utility>

#include <utils.h>

#include "swapchain.h"
#include "vulkan_context.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace
{
std::filesystem::path executable_directory()
{
	std::wstring path(MAX_PATH, L'\0');
	for (;;)
	{
		const auto length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
		if (length == 0)
		{
			throw std::runtime_error("Failed to locate the GenesisVK executable.");
		}
		if (length < path.size())
		{
			path.resize(length);
			return std::filesystem::path(path).parent_path();
		}
		path.resize(path.size() * 2);
	}
}
}

GraphicsPipeline::GraphicsPipeline(GraphicsPipelineConfiguration config)
	: config_(std::move(config)), layout_(create_pipeline_layout()), pipeline_(create_graphics_pipeline())
{
}
void GraphicsPipeline::recreate()
{
	pipeline_ = create_graphics_pipeline();
}

vk::raii::Pipeline const& GraphicsPipeline::handle() const
{
	return pipeline_;
}

vk::raii::PipelineLayout const& GraphicsPipeline::layout() const
{
	return layout_;
}

vk::raii::PipelineLayout GraphicsPipeline::create_pipeline_layout() const
{
	const vk::PipelineLayoutCreateInfo layoutInfo{
		.setLayoutCount = config_.descriptorSetLayout ? 1u : 0u,
		.pSetLayouts = config_.descriptorSetLayout ? &config_.descriptorSetLayout : nullptr,
		.pushConstantRangeCount = static_cast<uint32_t>(config_.pushConstantRanges.size()),
		.pPushConstantRanges = config_.pushConstantRanges.data()
	};

	return { config_.vulkanContext.device(), layoutInfo };
}

vk::raii::Pipeline GraphicsPipeline::create_graphics_pipeline() const
{
	static const auto executableDirectory = executable_directory();
	const auto shaderPath = executableDirectory / config_.shader_code_path;
	const auto shaderCode = readFile(shaderPath);
	const vk::ShaderModuleCreateInfo shaderModuleInfo{
		.codeSize = shaderCode.size(),
		.pCode = reinterpret_cast<const uint32_t*>(shaderCode.data())
	};
	vk::raii::ShaderModule shaderModule(config_.vulkanContext.device(), shaderModuleInfo);

	const vk::PipelineShaderStageCreateInfo vertexShaderStage{
		.stage = vk::ShaderStageFlagBits::eVertex,
		.module = shaderModule,
		.pName = config_.vertex_shader_entry_point.c_str()
	};
	const vk::PipelineShaderStageCreateInfo hullShaderStage{
		.stage = vk::ShaderStageFlagBits::eTessellationControl,
		.module = shaderModule,
		.pName = "hullMain"
	};
	const vk::PipelineShaderStageCreateInfo domainShaderStage{
		.stage = vk::ShaderStageFlagBits::eTessellationEvaluation,
		.module = shaderModule,
		.pName = "domainMain"
	};
	const vk::PipelineShaderStageCreateInfo fragmentShaderStage{
		.stage = vk::ShaderStageFlagBits::eFragment,
		.module = shaderModule,
		.pName = config_.fragment_shader_entry_point.c_str()
	};
	std::vector<vk::PipelineShaderStageCreateInfo> shaderStages{ vertexShaderStage, fragmentShaderStage };

	// is tessellation enabled?
	bool is_tessellation_enabled = !config_.hull_shader_entry_point.empty() && !config_.domain_shader_entry_point.empty();
	if (is_tessellation_enabled)
	{
		const vk::PipelineShaderStageCreateInfo hullShaderStage{
			.stage = vk::ShaderStageFlagBits::eTessellationControl,
			.module = shaderModule,
			.pName = config_.hull_shader_entry_point.c_str()
		};

		const vk::PipelineShaderStageCreateInfo domainShaderStage{
			.stage = vk::ShaderStageFlagBits::eTessellationEvaluation,
			.module = shaderModule,
			.pName = config_.domain_shader_entry_point.c_str()
		};

		shaderStages.push_back(hullShaderStage);
		shaderStages.push_back(domainShaderStage);
	}

	const vk::PipelineVertexInputStateCreateInfo vertexInputState{
		.vertexBindingDescriptionCount = 1,
		.pVertexBindingDescriptions = &config_.vertexBinding,
		.vertexAttributeDescriptionCount = static_cast<uint32_t>(config_.vertexAttributes.size()),
		.pVertexAttributeDescriptions = config_.vertexAttributes.data()
	};
	const vk::PipelineInputAssemblyStateCreateInfo inputAssembly{
		.topology = config_.topology
	};

	const auto extent = config_.swapchain.extent();
	const vk::Viewport viewport{
		0.0f,
		static_cast<float>(extent.height),
		static_cast<float>(extent.width),
		-static_cast<float>(extent.height),
		0.0f,
		1.0f
	};
	const vk::Rect2D scissor = config_.scissor.value_or(vk::Rect2D{{0, 0}, extent});
	const vk::PipelineViewportStateCreateInfo viewportState{
		.viewportCount = 1,
		.pViewports = &viewport,
		.scissorCount = 1,
		.pScissors = &scissor
	};

	const auto colorFormat = config_.swapchain.surface_format().format;
	auto renderingInfo = config_.renderingInfo;
	if (renderingInfo.colorAttachmentCount == 1 && !renderingInfo.pColorAttachmentFormats)
	{
		renderingInfo.pColorAttachmentFormats = &colorFormat;
	}

	auto colorBlending = config_.colorBlending;
	if (colorBlending.attachmentCount == 1 && !colorBlending.pAttachments)
	{
		colorBlending.pAttachments = &config_.colorBlendAttachment;
	}
    
	vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> createInfoChain;
	if (is_tessellation_enabled)
	{
		createInfoChain = {
		   {
			   .stageCount = static_cast<uint32_t>(shaderStages.size()),
			   .pStages = shaderStages.data(),
			   .pVertexInputState = &vertexInputState,
			   .pInputAssemblyState = &inputAssembly,
			   .pTessellationState = &config_.tessellation,
			   .pViewportState = &viewportState,
			   .pRasterizationState = &config_.rasterizer,
			   .pMultisampleState = &config_.multisampling,
			   .pDepthStencilState = &config_.depthStencil,
			   .pColorBlendState = &colorBlending,
			   .layout = layout_,
			   .renderPass = nullptr
		   },
			renderingInfo
		};
	}
	else {

		 createInfoChain = {
			{
				.stageCount = static_cast<uint32_t>(shaderStages.size()),
				.pStages = shaderStages.data(),
				.pVertexInputState = &vertexInputState,
				.pInputAssemblyState = &inputAssembly,
				.pViewportState = &viewportState,
				.pRasterizationState = &config_.rasterizer,
				.pMultisampleState = &config_.multisampling,
				.pDepthStencilState = &config_.depthStencil,
				.pColorBlendState = &colorBlending,
				.layout = layout_,
				.renderPass = nullptr
			},
			renderingInfo
		};
	}
	

	return { config_.vulkanContext.device(), nullptr,
		createInfoChain.get<vk::GraphicsPipelineCreateInfo>() };
}
