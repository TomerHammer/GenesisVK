#pragma once

#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

// Standard includes
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <stdexcept>
#include <utils.h>

#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <chrono>
#include <algorithm>
#include <memory>

#include "renderer.h"
#include "buffer.h"
#include "buffer_uploader.h"
#include "descriptor_set_manager.h"
#include "graphics_pipeline_builder.h"
#include "swapchain.h"
#include "vulkan_context.h"
#include "window.h"
#include "camera.h"
#include "camera_controller.h"

enum  EDescriptorBinding : uint8_t
{
	UNIFORM_BUFFER = 0,
	NUM_BINDINGS
};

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
	{{1.0f, -1.0f}, {0.0f, 1.0f, 0.2f}},
	{{1.0f, 1.0f}, {0.0f, 1.0f, 0.2f}},
	{{-1.0f, 1.0f}, {0.0f, 1.0f, 0.2f}},
	{{-1.0f, -1.0f}, {0.0f, 1.0f, 0.2f}}
	};

const std::vector<uint16_t> indices = {
	0, 1, 2, 3 
};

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
};
static_assert(offsetof(OverlayPushConstants, worldYInCameraSpace) == 16);
static_assert(offsetof(OverlayPushConstants, worldZInCameraSpace) == 32);
static_assert(offsetof(OverlayPushConstants, framebufferWidth) == 48);
static_assert(sizeof(OverlayPushConstants) == 56);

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
		createInstance();
		createSurface();
		pickPhysicalDevice();
		printPhysicalDeviceProperties();
		createLogicalDevice();
		swapchain_ = std::make_unique<Swapchain>(vulkanContext_, window_, surface_);
		createDescriptorResources();
		surfacePipeline_ = std::make_unique<GraphicsPipeline>(
			configureSwapchainPipeline()
				.set_vertex_binding(Vertex::getBindingDescription())
				.set_vertex_attributes(Vertex::getAttributeDescriptions())
				.set_push_constant_ranges({})
				.set_topology(vk::PrimitiveTopology::ePatchList)
				.set_vertex_shader_entry_point("vertMain")
				.set_hull_shader_entry_point("hullMain")
				.set_domain_shader_entry_point("domainMain")
				.set_tessellation({
					.patchControlPoints = 4
				})
				.build());
		createCommandPool();
		createVertexBuffer();
		createAxisResources();
		createIndexBuffer();
		createUniformBuffers();
		writeUniformBufferDescriptors();
		renderer_ = std::make_unique<Renderer>(vulkanContext_, *swapchain_, [this]()
			{
				surfacePipeline_->recreate();
				axisPipeline_->recreate();
			});
		set_framebuffer_resize_callback();
	}

	GraphicsPipelineBuilder configureSwapchainPipeline() const
	{
		GraphicsPipelineBuilder builder(vulkanContext_, *swapchain_, descriptorResources_->layout());
		builder.set_shader_code_path("assets/spir-v/shader.spv")
			.set_fragment_shader_entry_point("fragMain")
			.set_rasterizer({
				.depthClampEnable = vk::False,
				.rasterizerDiscardEnable = vk::False,
				.polygonMode = vk::PolygonMode::eFill,
				.cullMode = vk::CullModeFlagBits::eBack,
				.frontFace = vk::FrontFace::eCounterClockwise,
				.depthBiasEnable = vk::False,
				.lineWidth = 1.0f
			})
			.set_multisampling({
				.rasterizationSamples = vk::SampleCountFlagBits::e1,
				.sampleShadingEnable = vk::False
			})
			.set_color_blend_attachment({
				.blendEnable = vk::False,
				.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
					vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA
			})
			.set_color_blending({
				.logicOpEnable = vk::False,
				.logicOp = vk::LogicOp::eCopy,
				.attachmentCount = 1
			})
			.set_rendering_info({.colorAttachmentCount = 1});
		// Pipeline creation reads the current swapchain format and uses its full extent for the scissor.
		return builder;
	}

	void createDescriptorResources()
	{
		const vk::DescriptorSetLayoutBinding uniformBinding{
			.binding = EDescriptorBinding::UNIFORM_BUFFER,
			.descriptorType = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = 1,
			.stageFlags = vk::ShaderStageFlagBits::eVertex | vk::ShaderStageFlagBits::eTessellationEvaluation
		};
		const vk::DescriptorPoolSize uniformPoolSize{
			.type = vk::DescriptorType::eUniformBuffer,
			.descriptorCount = MAX_FRAMES_IN_FLIGHT
		};
		descriptorResources_ = std::make_unique<DescriptorSetManager>(
			vulkanContext_, std::vector{ uniformBinding }, std::vector{ uniformPoolSize }, MAX_FRAMES_IN_FLIGHT);
	}

	void writeUniformBufferDescriptors()
	{
		for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
		{
			descriptorResources_->write_buffer(i, EDescriptorBinding::UNIFORM_BUFFER, vk::DescriptorType::eUniformBuffer,
				uniformBuffers_[i], 0, sizeof(UniformBufferObject));
		}
	}

	void updateUniformBuffer(uint32_t frameIndex)
	{
		static auto startTime = std::chrono::high_resolution_clock::now();
		auto currentTime = std::chrono::high_resolution_clock::now();
		float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();

		UniformBufferObject ubo{};
		ubo.model = glm::scale(glm::mat4(1.0f), glm::vec3(256.0f, 256.0f, 256.0f));
		ubo.view = camera_.view_matrix();
		const auto extent = swapchain_->extent();
		ubo.proj = camera_.projection_matrix(static_cast<float>(extent.width) / static_cast<float>(extent.height));

		memcpy(uniformBuffersMapped_[frameIndex], &ubo, sizeof(ubo));
	}

	void createUniformBuffers()
	{
		for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++)
		{
			constexpr vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
			uniformBuffers_.emplace_back(vulkanContext_.device(), vulkanContext_.physical_device(),
				bufferSize, vk::BufferUsageFlagBits::eUniformBuffer,
				vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
			uniformBuffersMapped_.emplace_back(uniformBuffers_.back().map(0, bufferSize));
		}
	}

	void createIndexBuffer()
	{
		const vk::DeviceSize bufferSize = sizeof(indices[0]) * indices.size();
		indexBuffer_ = BufferUploader::upload(vulkanContext_, indices.data(), bufferSize, vk::BufferUsageFlagBits::eIndexBuffer);
	}
	void createVertexBuffer()
	{
		const vk::DeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();
		vertexBuffer_ = BufferUploader::upload(vulkanContext_, vertices.data(), bufferSize, vk::BufferUsageFlagBits::eVertexBuffer);
	}

	void createAxisResources()
	{
		axisPipeline_ = std::make_unique<GraphicsPipeline>(
			configureSwapchainPipeline()
				.set_vertex_binding(AxisVertex::getBindingDescription())
				.set_vertex_attributes(AxisVertex::getAttributeDescriptions())
				.set_topology(vk::PrimitiveTopology::eLineList)
				.set_vertex_shader_entry_point("overlayVertMain")
				.set_push_constant_ranges({{
					.stageFlags = vk::ShaderStageFlagBits::eVertex,
					.offset = 0,
					.size = sizeof(OverlayPushConstants)
				}})
				.build());
		axisVertexBuffer_ = BufferUploader::upload(vulkanContext_, axisVertices.data(),
			sizeof(AxisVertex) * axisVertices.size(), vk::BufferUsageFlagBits::eVertexBuffer);
	}

	void recordScene(vk::raii::CommandBuffer& commandBuffer, uint32_t frameIndex)
	{
		commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics,surfacePipeline_->handle());
		commandBuffer.bindVertexBuffers(0, *vertexBuffer_.handle(), {0});
		commandBuffer.bindIndexBuffer(*indexBuffer_.handle(), 0, vk::IndexType::eUint16);
		commandBuffer.bindDescriptorSets(vk::PipelineBindPoint::eGraphics,surfacePipeline_->layout(), 0,
			*descriptorResources_->set(frameIndex), nullptr);
		commandBuffer.drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);

		// Draw last, using only camera rotation (no translation or perspective).
		commandBuffer.bindPipeline(vk::PipelineBindPoint::eGraphics, axisPipeline_->handle());
		commandBuffer.bindVertexBuffers(0, *axisVertexBuffer_.handle(), {0});
		const auto extent = swapchain_->extent();
		const glm::mat3 rotation(camera_.view_matrix());
		const OverlayPushConstants overlay{
			glm::vec4(rotation[0], 0.0f), glm::vec4(rotation[1], 0.0f), glm::vec4(rotation[2], 0.0f),
			static_cast<float>(extent.width), static_cast<float>(extent.height)};
		commandBuffer.pushConstants<OverlayPushConstants>(axisPipeline_->layout(),
			vk::ShaderStageFlagBits::eVertex, 0, overlay);
		commandBuffer.draw(static_cast<uint32_t>(axisVertices.size()), 1, 0, 0);
	}

	// command pool for graphics and presentation queue family
	void createCommandPool()
	{
		vulkanContext_.createCommandPool();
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
		auto previousFrameTime = std::chrono::steady_clock::now();
		while (!window_.should_close())
		{
			Window::sync();
			const auto currentFrameTime = std::chrono::steady_clock::now();
			const float deltaSeconds = std::min(std::chrono::duration<float>(currentFrameTime - previousFrameTime).count(), 0.1f);
			previousFrameTime = currentFrameTime;
			cameraController_.update(window_, camera_, deltaSeconds);
			renderer_->draw_frame([this](vk::raii::CommandBuffer& commandBuffer, uint32_t frameIndex)
				{
					updateUniformBuffer(frameIndex);
					recordScene(commandBuffer, frameIndex);
				});
		}
		vulkanContext_.device().waitIdle();
	}
	
	void set_framebuffer_resize_callback()
	{
		window_.set_framebuffer_resize_callback([this](int, int) { renderer_->notify_framebuffer_resized(); });
	}

	// members
	Window window_;
	Camera camera_;
	CameraController cameraController_;
	VulkanContext vulkanContext_;

	vk::raii::SurfaceKHR surface_ = nullptr;

	std::unique_ptr<Swapchain> swapchain_;

	Buffer vertexBuffer_;
	Buffer indexBuffer_;
	Buffer axisVertexBuffer_;

	std::vector<Buffer> uniformBuffers_;
	std::vector<void*> uniformBuffersMapped_;

	std::unique_ptr<DescriptorSetManager> descriptorResources_;
	std::unique_ptr<GraphicsPipeline> surfacePipeline_;
	std::unique_ptr<GraphicsPipeline> axisPipeline_;
	std::unique_ptr<Renderer> renderer_;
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
