#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

// Standard includes
#include <iostream>
#include <cstdlib>
#include <stdexcept>
#include <utils.h>

#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <chrono>

#include "vulkan_context.h"
#include "window.h"


constexpr int MAX_FRAMES_IN_FLIGHT = 2;

struct Vertex
{
	glm::vec2 pos;
	glm::vec3 color;

	static vk::VertexInputBindingDescription getBindingDescription()
	{
		return vk::VertexInputBindingDescription{
			.binding = 0,
			.stride = sizeof(Vertex),
			.inputRate = vk::VertexInputRate::eVertex
		};
	}

	static std::vector<vk::VertexInputAttributeDescription> getAttributeDescriptions()
	{
		return {
			vk::VertexInputAttributeDescription{
				.location = 0,
				.binding = 0,
				.format = vk::Format::eR32G32Sfloat,
				.offset = offsetof(Vertex, pos)
			},
			vk::VertexInputAttributeDescription{
				.location = 1,
				.binding = 0,
				.format = vk::Format::eR32G32B32Sfloat,
				.offset = offsetof(Vertex, color)
			}
		};
	}
};

const std::vector<Vertex> vertices = {
	{{0.5f, -0.5f}, {1.0f, 0.0f, 0.0f}},
	{{0.5f, 0.5f}, {0.0f, 1.0f, 0.0f}},
	{{-0.5f, 0.5f}, {0.0f, 0.0f, 1.0f}},
	{{-0.5f, -0.5f}, {1.0f, 1.0f, 1.0f}}
	};

const std::vector<uint16_t> indices = {
	0, 1, 2, 2, 3, 0
};

struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

class Application
{
public:
	void run()
	{
		initVulkan();
		mainLoop();
		// Cleanup should be handled via d'tors as for RAII proper usage.
	}

private:
	void initVulkan()
	{
		set_framebuffer_resize_callback();
		createInstance();
		createSurface();
		pickPhysicalDevice();
		printPhysicalDeviceProperties();
		createLogicalDevice();
		createSwapChain();
		createImageViews();
		createDescriptorSetLayout();
		createGraphicsPipeline();
		createCommandPool();
		createVertexBuffer();
		createIndexBuffer();
		createUniformBuffers();
		createDescriptorPool();
		createDescriptorSets();
		createCommandBuffers();
		createSyncObjects();
	}

	void createDescriptorSets()
	{
		std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAMES_IN_FLIGHT, *descriptorSetLayout_);
		vk::DescriptorSetAllocateInfo allocateInfo{.descriptorPool = *descriptorPool_, .descriptorSetCount = static_cast<uint32_t>(layouts.size()), .pSetLayouts = layouts.data()};

		descriptorSets_ = vulkanContext_.device().allocateDescriptorSets(allocateInfo); 

		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			vk::DescriptorBufferInfo bufferInfo{ .buffer = *uniformBuffers_[i], .offset = 0, .range = sizeof(UniformBufferObject) };
			vk::WriteDescriptorSet descriptorWrite{.dstSet = descriptorSets_[i], .dstBinding = 0, .dstArrayElement = 0, .descriptorCount = 1, .descriptorType = vk::DescriptorType::eUniformBuffer, .pBufferInfo = &bufferInfo};
			vulkanContext_.device().updateDescriptorSets(descriptorWrite, nullptr);
		}
	}
	void createDescriptorPool()
	{
		vk::DescriptorPoolSize poolSize{ .type = vk::DescriptorType::eUniformBuffer, .descriptorCount = MAX_FRAMES_IN_FLIGHT };
		vk::DescriptorPoolCreateInfo poolInfo{.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet, .maxSets = MAX_FRAMES_IN_FLIGHT, .poolSizeCount = 1, .pPoolSizes = &poolSize };

		descriptorPool_ = vk::raii::DescriptorPool(vulkanContext_.device(), poolInfo);
	}

	void updateUniformBuffer(uint32_t frameIndex)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();
		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		UniformBufferObject ubo{};
		ubo.model = glm::rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.view = glm::lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
		ubo.proj = glm::perspective(glm::radians(45.0f),static_cast<float>(swapChainExtent_.width) / static_cast<float>(swapChainExtent_.height), 0.1f, 10.0f);

		memcpy(uniformBuffersMapped_[frameIndex], &ubo, sizeof(ubo));
	}

	void createUniformBuffers()
	{
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
			auto [uniformBuffer, uniformBufferMemory] = createBuffer(bufferSize, vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
			uniformBuffers_.emplace_back(std::move(uniformBuffer));
			uniformBuffersMemory_.emplace_back(std::move(uniformBufferMemory));
			uniformBuffersMapped_.emplace_back(uniformBuffersMemory_.back().mapMemory(0, sizeof(UniformBufferObject)));
		}
	}

	void createDescriptorSetLayout()
	{
		vk::DescriptorSetLayoutBinding uboLayoutBinding{
			.binding = 0,
			.descriptorType = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eVertex
		};

		vk::DescriptorSetLayoutCreateInfo layoutInfo{
			.bindingCount = 1,
			.pBindings = &uboLayoutBinding
		};
		
		descriptorSetLayout_ = vk::raii::DescriptorSetLayout(vulkanContext_.device(), layoutInfo);

	}

	void createIndexBuffer()
	{
		vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();
		auto [stagingBuffer, stagingBufferMemory] = createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);

		void *dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
		memcpy(dataStaging, indices.data(), bufferSize);
		stagingBufferMemory.unmapMemory();

		std::tie(indexBuffer_, indexBufferMemory_) = createBuffer(bufferSize, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal);

		copyBuffer(stagingBuffer, indexBuffer_, bufferSize);
	}
	void copyBuffer(const vk::raii::Buffer &srcBuffer, const vk::raii::Buffer &dstBuffer, vk::DeviceSize size)
	{
		vk::CommandBufferAllocateInfo allocInfo{ .commandPool = vulkanContext_.command_pool(), .level = vk::CommandBufferLevel::ePrimary, .commandBufferCount = 1 };
		vk::raii::CommandBuffer commandBuffer = std::move(vk::raii::CommandBuffers(vulkanContext_.device(), allocInfo).front());
		commandBuffer.begin(vk::CommandBufferBeginInfo{ .flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit });
		commandBuffer.copyBuffer(*srcBuffer, *dstBuffer,vk::BufferCopy(0,0,size));
		commandBuffer.end();
		const vk::SubmitInfo submitInfo{ .commandBufferCount = 1, .pCommandBuffers = &*commandBuffer };
		vulkanContext_.graphics_queue().submit(submitInfo, nullptr);
		vulkanContext_.graphics_queue().waitIdle();
	}
	std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties)
	{
		vk::BufferCreateInfo   bufferInfo{ .size = size, .usage = usage, .sharingMode = vk::SharingMode::eExclusive };
		vk::raii::Buffer       buffer = vk::raii::Buffer(vulkanContext_.device(), bufferInfo);
		vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();
		vk::MemoryAllocateInfo allocInfo{ .allocationSize = memRequirements.size, .memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties) };
		vk::raii::DeviceMemory bufferMemory = vk::raii::DeviceMemory(vulkanContext_.device(), allocInfo);
		buffer.bindMemory(*bufferMemory, 0);
		return { std::move(buffer), std::move(bufferMemory) };
	}
	
	uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties)
	{
		vk::PhysicalDeviceMemoryProperties memProperties = vulkanContext_.physical_device().getMemoryProperties();
		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}
		throw std::runtime_error("Failed to find suitable memory type");
	}
	void createVertexBuffer()
	{
		vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
		
		auto [stagingBuffer, stagingBufferMemory] = createBuffer(bufferSize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);

		void *dataStaging = stagingBufferMemory.mapMemory(0, bufferSize);
		memcpy(dataStaging, vertices.data(), bufferSize);
		stagingBufferMemory.unmapMemory();
		
		std::tie(vertexBuffer_, vertexBufferMemory_) = createBuffer(bufferSize, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst,vk::MemoryPropertyFlagBits::eDeviceLocal);
		
		copyBuffer(stagingBuffer, vertexBuffer_, bufferSize);
	}

	void cleanupSwapChain()
	{
		swapChainImageViews_.clear();
		swapChain_ = nullptr;
	}

	void recreateSwapChain()
	{
		// handle window minimization by querying the framebuffer size and waiting for it to be non-zero
		// if it is zero - query whether it should be closed and if so - return from the function
		int width = 0 , height = 0;
		window_.getFramebufferSize(width, height);
		while (width == 0 || height == 0 && window_.should_close())
		{
			window_.getFramebufferSize(width, height);
			window_.wait();
		}
		
		if (window_.should_close())
		{
			return;
		}

		vulkanContext_.device().waitIdle();

		cleanupSwapChain();

		createSwapChain();
		createImageViews();
	}

	void createSyncObjects()
	{
		assert(presentCompleteSemaphores_.empty() && renderCompleteSemaphores_.empty() && inFlightFences_.empty());
		for (size_t i = 0; i < swapChainImages_.size(); i++)
		{
			renderCompleteSemaphores_.emplace_back(vulkanContext_.device(), vk::SemaphoreCreateInfo{});
		}
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			presentCompleteSemaphores_.emplace_back(vulkanContext_.device(), vk::SemaphoreCreateInfo{});
			inFlightFences_.emplace_back(vulkanContext_.device(), vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
		}
	}

	void drawFrame()
	{
		auto fenceResult = vulkanContext_.device().waitForFences(*inFlightFences_[frameIndex],vk::True, std::numeric_limits<uint64_t>::max());
		if (fenceResult != vk::Result::eSuccess)
		{
			throw std::runtime_error("Failed to wait for draw fence");
		}
	
		auto [result, imageIndex] = swapChain_.acquireNextImage(std::numeric_limits<uint64_t>::max(), *presentCompleteSemaphores_[frameIndex], nullptr);
		// Check if the swap chain is out of date (e.g. window resized) and needs to be recreated
		if (result == vk::Result::eErrorOutOfDateKHR)
		{
			recreateSwapChain();
			return;
		}
		else if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
		{
			assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
			throw std::runtime_error("Failed to acquire swap chain image");
		}

		vulkanContext_.device().resetFences(*inFlightFences_[frameIndex]);

		recordCommandBuffer(imageIndex);

		updateUniformBuffer(frameIndex);
		vk::PipelineStageFlags waitDestinantionStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
		const vk::SubmitInfo submitInfo{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*presentCompleteSemaphores_[frameIndex],
			.pWaitDstStageMask = &waitDestinantionStageMask,
			.commandBufferCount = 1,
			.pCommandBuffers = &*commandBuffers_[frameIndex],
			.signalSemaphoreCount = 1,
			.pSignalSemaphores = &*renderCompleteSemaphores_[imageIndex]
		};
		vulkanContext_.graphics_queue().submit(submitInfo, *inFlightFences_[frameIndex]);

		const vk::PresentInfoKHR presentInfoKHR{
			.waitSemaphoreCount = 1,
			.pWaitSemaphores = &*renderCompleteSemaphores_[imageIndex],
			.swapchainCount = 1,
			.pSwapchains = &*swapChain_,
			.pImageIndices = &imageIndex
		};

		result = vulkanContext_.graphics_queue().presentKHR(presentInfoKHR);
		// Check if the swap chain is out of date (e.g. window resized) and needs to be recreated
		if ((result == vk::Result::eErrorOutOfDateKHR) || (result == vk::Result::eSuboptimalKHR) || frameBufferResized)
		{
			frameBufferResized = false;
			recreateSwapChain();
		}
		else 
		{
			assert(result == vk::Result::eSuccess);
		}

		frameIndex = (frameIndex + 1) % MAX_FRAMES_IN_FLIGHT;
	}

	void transition_image_layout(
		uint32_t                imageIndex,
		vk::ImageLayout         old_layout,
		vk::ImageLayout         new_layout,
		vk::AccessFlags2        src_access_mask,
		vk::AccessFlags2        dst_access_mask,
		vk::PipelineStageFlags2 src_stage_mask,
		vk::PipelineStageFlags2 dst_stage_mask)
	{
		vk::ImageMemoryBarrier2 barrier = {
			.srcStageMask = src_stage_mask,
			.srcAccessMask = src_access_mask,
			.dstStageMask = dst_stage_mask,
			.dstAccessMask = dst_access_mask,
			.oldLayout = old_layout,
			.newLayout = new_layout,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = swapChainImages_[imageIndex],
			.subresourceRange = {
				   .aspectMask = vk::ImageAspectFlagBits::eColor,
				   .baseMipLevel = 0,
				   .levelCount = 1,
				   .baseArrayLayer = 0,
				   .layerCount = 1} };
		vk::DependencyInfo dependency_info = {
			.dependencyFlags = {},
			.imageMemoryBarrierCount = 1,
			.pImageMemoryBarriers = &barrier };
		commandBuffers_[frameIndex].pipelineBarrier2(dependency_info);
	}

	void recordCommandBuffer(uint32_t imageIndex)
	{
		auto& commandBuffer = commandBuffers_[frameIndex];
		commandBuffer.begin(vk::CommandBufferBeginInfo{});
		transition_image_layout(imageIndex, vk::ImageLayout::eUndefined, vk::ImageLayout::eColorAttachmentOptimal,
			vk::AccessFlagBits2::eNone, vk::AccessFlagBits2::eColorAttachmentWrite,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eColorAttachmentOutput);

		vk::ClearValue clearColor = vk::ClearColorValue{ 0.0f, 0.0f, 0.0f, 1.0f };
		vk::RenderingAttachmentInfo attachmentInfo{
			.imageView = swapChainImageViews_[imageIndex],
			.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
			.loadOp = vk::AttachmentLoadOp::eClear,
			.storeOp = vk::AttachmentStoreOp::eStore,
			.clearValue = clearColor
		};
		vk::RenderingInfo renderingInfo{
			.renderArea = vk::Rect2D{ {0, 0}, swapChainExtent_ },
			.layerCount = 1,
			.colorAttachmentCount = 1,
			.pColorAttachments = &attachmentInfo
		};

		commandBuffer.beginRendering(renderingInfo);
		commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, graphicsPipeline_);
		commandBuffer.bindVertexBuffers(0, *vertexBuffer_, {0});
		commandBuffer.bindIndexBuffer(indexBuffer_, 0, vk::IndexType::eUint16);
		commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,pipelineLayout_,0, *descriptorSets_[frameIndex],nullptr);
		commandBuffer.drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
		commandBuffer.endRendering();

		transition_image_layout(imageIndex, vk::ImageLayout::eColorAttachmentOptimal, vk::ImageLayout::ePresentSrcKHR,
			vk::AccessFlagBits2::eColorAttachmentWrite, vk::AccessFlagBits2::eNone,
			vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eNone);
		commandBuffer.end();
	}

	void createCommandBuffers() 
	{
		vk::CommandBufferAllocateInfo allocInfo{
			.commandPool = vulkanContext_.command_pool(),
			.level = vk::CommandBufferLevel::ePrimary,
			.commandBufferCount = MAX_FRAMES_IN_FLIGHT
		};
		commandBuffers_ = std::move(vk::raii::CommandBuffers(vulkanContext_.device(), allocInfo));
	}

	// command pool for graphics and presentation queue family
	void createCommandPool()
	{
		vulkanContext_.createCommandPool();
	}

	[[nodiscard]] vk::raii::ShaderModule createShaderModule(const std::vector<char>& code) const
	{
		vk::ShaderModuleCreateInfo shaderModuleCreateInfo{
			.codeSize = code.size(),
			.pCode = reinterpret_cast<const uint32_t*>(code.data())
		};
		return vk::raii::ShaderModule(vulkanContext_.device(), shaderModuleCreateInfo);
	}
	void createGraphicsPipeline()
	{
		auto shaderCode = readFile("assets/spir-v/shader.spv");
		vk::raii::ShaderModule shaderModule = createShaderModule(shaderCode);

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo{.stage = vk::ShaderStageFlagBits::eVertex,.module = shaderModule,.pName = "vertMain"};
		vk::PipelineShaderStageCreateInfo fragShaderStageInfo{.stage = vk::ShaderStageFlagBits::eFragment,.module = shaderModule,.pName = "fragMain"};
		
		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		auto bindingDescription = Vertex::getBindingDescription();
		auto attributeDescriptions = Vertex::getAttributeDescriptions();
		vk::PipelineVertexInputStateCreateInfo vertexInputState{
			.vertexBindingDescriptionCount = 1,
			.pVertexBindingDescriptions = &bindingDescription,
			.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size()),
			.pVertexAttributeDescriptions = attributeDescriptions.data()
		};

		vk::PipelineInputAssemblyStateCreateInfo input_assembly{ .topology = vk::PrimitiveTopology::eTriangleList};
		vk::Viewport viewport{ 0.0f, static_cast<float>(swapChainExtent_.height), static_cast<float>(swapChainExtent_.width),-static_cast<float>(swapChainExtent_.height), 0.0f, 1.0f };
		vk::Rect2D scissor{ {0, 0}, swapChainExtent_ };
		vk::PipelineViewportStateCreateInfo viewportState{ .viewportCount = 1, .pViewports = &viewport, .scissorCount = 1, .pScissors = &scissor };
		
		vk::PipelineRasterizationStateCreateInfo rasterizer{
			.depthClampEnable = VK_FALSE, // If VK_TRUE, clamps depth values instead of discarding fragments that are outside the near and far planes. Requires enabling the depthClamp device feature.
			.rasterizerDiscardEnable = VK_FALSE, // If VK_TRUE, geometry never passes through the rasterizer stage.
			.polygonMode = vk::PolygonMode::eFill,
			.cullMode = vk::CullModeFlagBits::eBack,
			.frontFace = vk::FrontFace::eCounterClockwise,
			.depthBiasEnable = VK_FALSE, // If VK_TRUE, then depth values are biased by constant and slope factors..
			.lineWidth = 1.0f 
		};
		
		vk::PipelineMultisampleStateCreateInfo multisampling{
			.rasterizationSamples = vk::SampleCountFlagBits::e1,
			.sampleShadingEnable = VK_FALSE
		};

		vk::PipelineColorBlendAttachmentState colorBlendAttachment{
			.blendEnable = vk::False,
			.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
		};
		vk::PipelineColorBlendStateCreateInfo colorBlending{
			.logicOpEnable = vk::False,.logicOp = vk::LogicOp::eCopy,.attachmentCount = 1,.pAttachments = &colorBlendAttachment
		};

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo{ .setLayoutCount = 1,.pSetLayouts = &*descriptorSetLayout_, .pushConstantRangeCount = 0 };
		pipelineLayout_ = vk::raii::PipelineLayout(vulkanContext_.device(), pipelineLayoutInfo);

		vk::PipelineRenderingCreateInfo pipelineRenderingCreateInfo{ .colorAttachmentCount = 1, .pColorAttachmentFormats = &swapChainSurfaceFormat_.format };
		vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain{
			{
				.stageCount = 2,
				.pStages = shaderStages,
				.pVertexInputState = &vertexInputState,
				.pInputAssemblyState = &input_assembly,
				.pViewportState = &viewportState,

				.pRasterizationState = &rasterizer,
				.pMultisampleState = &multisampling,
				.pColorBlendState = &colorBlending,
				.pDynamicState = nullptr,
				.layout = pipelineLayout_,
				.renderPass =nullptr,
			},
			{.colorAttachmentCount = 1, .pColorAttachmentFormats = &swapChainSurfaceFormat_.format}
		};
		
		graphicsPipeline_ = vk::raii::Pipeline(vulkanContext_.device(), nullptr,pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());

	}

	void createImageViews()
	{
		assert(swapChainImageViews_.empty());

		// Component fields are set to default eIdentity, 
		// which means that the image is viewed as is,
		// without any swizzling or other transformations.
		vk::ImageViewCreateInfo imageViewCreateInfo {
			.viewType = vk::ImageViewType::e2D,
			.format = swapChainSurfaceFormat_.format,
			.subresourceRange = {
				.aspectMask = vk::ImageAspectFlagBits::eColor,
				.baseMipLevel = 0,
				.levelCount = 1,
				.baseArrayLayer = 0,
				.layerCount = 1
			}
		};
		for (auto &image : swapChainImages_)
		{
			imageViewCreateInfo.image = image;
			swapChainImageViews_.emplace_back(vulkanContext_.device(), imageViewCreateInfo);
		}
	}

	void printPhysicalDeviceProperties()
	{
		std::cout << "Physical Device Properties:" << "\n";
		vk::PhysicalDeviceProperties properties = vulkanContext_.physical_device().getProperties();
		std::cout << "\t API Version: " << properties.apiVersion << "\n";
		std::cout << "\t Driver Version: " << properties.driverVersion << "\n";
		std::cout << "\t Vendor ID: " << properties.vendorID << "\n";
		std::cout << "\t Device ID: " << properties.deviceID << "\n";
		std::cout << "\t Device Name: " << properties.deviceName << "\n";
	}

	void createSwapChain()
	{
		vk::SurfaceCapabilitiesKHR surfaceCapabilities = vulkanContext_.physical_device().getSurfaceCapabilitiesKHR(static_cast<vk::SurfaceKHR>(*surface_));

		swapChainExtent_ = chooseSwapExtent(surfaceCapabilities);

		vk::PresentModeKHR presentMode = chooseSwapPresentMode(vulkanContext_.physical_device().getSurfacePresentModesKHR(*surface_));

		swapChainSurfaceFormat_= chooseSwapSurfaceFormat(vulkanContext_.physical_device().getSurfaceFormatsKHR(*surface_));

		uint32_t minImageCount = chooseSwapMinImageCount(surfaceCapabilities);

		vk::SwapchainCreateInfoKHR swapchainCreateInfo{
			.surface = static_cast<vk::SurfaceKHR>(*surface_),
			.minImageCount = minImageCount,
			.imageFormat = swapChainSurfaceFormat_.format,
			.imageColorSpace = swapChainSurfaceFormat_.colorSpace,
			.imageExtent = swapChainExtent_,
			.imageArrayLayers = 1,
			.imageUsage = vk::ImageUsageFlagBits::eColorAttachment,
			.imageSharingMode = vk::SharingMode::eExclusive,
			.preTransform = surfaceCapabilities.currentTransform,
			.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque,
			.presentMode = presentMode,
			.clipped = VK_TRUE
		};
		swapchainCreateInfo.oldSwapchain = nullptr; // hardcoded for now

		swapChain_ = vk::raii::SwapchainKHR(vulkanContext_.device(), swapchainCreateInfo);
		swapChainImages_ = swapChain_.getImages();
	}

	uint32_t chooseSwapMinImageCount(vk::SurfaceCapabilitiesKHR const& capabilities)
	{
		// The minimum number of images in the swapchain is at least 3 for triple buffering, 
		// but it must also be at least the minimum image count supported by the surface.
		// 0 means that there is no limit on the maximum number of images, so we can use 3 in that case for triple buffering.
		auto minImageCount = std::max(3u, capabilities.minImageCount);
		if ((capabilities.maxImageCount > 0) && (minImageCount > capabilities.maxImageCount))
		{
			minImageCount = capabilities.maxImageCount;
		}
		return minImageCount;
	}

	vk::Extent2D chooseSwapExtent(vk::SurfaceCapabilitiesKHR const &capabilities)
	{
		// If the width and height are not set to the special value of UINT32_MAX, then we can use the current extent
		// because value of UINT32_MAX means that the surface size will be determined by the extent of a swapchain image.
		if (capabilities.currentExtent.width != std::numeric_limits<uint32_t>::max())
		{
			return capabilities.currentExtent;
		}

		int width, height;
		window_.getFramebufferSize(width, height);
		return {std::clamp<uint32_t>(static_cast<uint32_t>(width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width)
			    , std::clamp<uint32_t>(static_cast<uint32_t>(height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height)};
	}

	vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes)
	{
		for (const auto& availablePresentMode : availablePresentModes)
		{
			if (availablePresentMode == vk::PresentModeKHR::eMailbox) // Triple buffering, no tearing - energy hungry, but smoothest experience
			{
				return availablePresentMode;
			}
		}
		return vk::PresentModeKHR::eFifo; // V-Sync
	}

	vk::SurfaceFormatKHR chooseSwapSurfaceFormat(std::vector<vk::SurfaceFormatKHR> const& availableFormats)
	{
		for (const auto& availableFormat : availableFormats)
		{
			if (availableFormat.format == vk::Format::eB8G8R8A8Srgb && availableFormat.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear)
			{
				return availableFormat;
			}
		}
		return availableFormats.front();
	}
	void createSurface()
	{
		surface_ = window_.create_surface(vulkanContext_.instance());
	}
	
	void createLogicalDevice()
	{
		vulkanContext_.createLogicalDevice(surface_);
	}

	// Pick a suitable physical device from the available physical devices for this Vulkan instance
	void pickPhysicalDevice()
	{
		vulkanContext_.pickPhysicalDevice(surface_);
	}

	void createInstance()
	{
		vulkanContext_.createInstance(window_);
	}

	void mainLoop()
	{

		while (!window_.should_close())
		{
			Window::sync();
			drawFrame();
		}
		vulkanContext_.device().waitIdle();
	}
	
	void set_framebuffer_resize_callback()
	{
		window_.set_framebuffer_resize_callback([this](int width, int height) {this->frameBufferResized = true;});
	}

	// members
	Window window_;
	VulkanContext vulkanContext_;

	vk::raii::SurfaceKHR surface_ = nullptr;

	vk::raii::SwapchainKHR swapChain_ = nullptr;
	std::vector<vk::Image> swapChainImages_;
	vk::SurfaceFormatKHR swapChainSurfaceFormat_;
	vk::Extent2D swapChainExtent_;

	std::vector<vk::raii::ImageView> swapChainImageViews_;

	vk::raii::DescriptorSetLayout descriptorSetLayout_ = nullptr;
	vk::raii::PipelineLayout pipelineLayout_ = nullptr;
	vk::raii::Pipeline graphicsPipeline_ = nullptr;

	std::vector<vk::raii::CommandBuffer> commandBuffers_;

	std::vector<vk::raii::Semaphore> presentCompleteSemaphores_;
	std::vector<vk::raii::Semaphore> renderCompleteSemaphores_;
	std::vector<vk::raii::Fence> inFlightFences_;

	uint32_t frameIndex = 0;

	bool frameBufferResized = false;

	vk::raii::Buffer vertexBuffer_ = nullptr;
	vk::raii::DeviceMemory vertexBufferMemory_ = nullptr;
	vk::raii::Buffer indexBuffer_ = nullptr;
	vk::raii::DeviceMemory indexBufferMemory_ = nullptr;

	std::vector<vk::raii::Buffer> uniformBuffers_;
	std::vector<vk::raii::DeviceMemory> uniformBuffersMemory_;
	std::vector<void*> uniformBuffersMapped_;

	vk::raii::DescriptorPool descriptorPool_ = nullptr;
	std::vector<vk::raii::DescriptorSet> descriptorSets_;



};
int main()
{
	try
	{
		Application app;
		app.run();
	}
	catch (std::exception &e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}

	return EXIT_SUCCESS;
}
