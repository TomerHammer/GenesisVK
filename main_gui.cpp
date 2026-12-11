#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "main_gui.h"

#include <stdexcept>
#include <string>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_vulkan.h>

#include "swapchain.h"
#include "vulkan_context.h"
#include "window.h"

MainGui::MainGui(Window const& window, VulkanContext const& vulkanContext,
	Swapchain const& swapchain, vk::Format depthFormat)
	: vulkanContext_(vulkanContext), depthFormat_(depthFormat), context_(ImGui::CreateContext())
{
	try
	{
		ImGui::GetIO().IniFilename = nullptr;
		auto& style = ImGui::GetStyle();
		style.ScaleAllSizes(2.0f);
		style.FontScaleMain = 2.0f;
		if (!ImGui_ImplGlfw_InitForVulkan(window.handle(), true))
		{
			throw std::runtime_error("Failed to initialize the ImGui GLFW backend");
		}
		update_swapchain(swapchain);
	}
	catch (...)
	{
		shutdown();
		throw;
	}
}

MainGui::~MainGui()
{
	// Submitted frames may still reference the backend's Vulkan resources.
	vkDeviceWaitIdle(static_cast<VkDevice>(*vulkanContext_.device()));
	shutdown();
}

void MainGui::shutdown()
{
	if (ImGui::GetIO().BackendRendererUserData)
	{
		ImGui_ImplVulkan_Shutdown();
	}
	if (ImGui::GetIO().BackendPlatformUserData)
	{
		ImGui_ImplGlfw_Shutdown();
	}
	ImGui::DestroyContext(context_);
}

void MainGui::begin_frame()
{
	ImGui_ImplVulkan_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	ImGui::NewFrame();
}

void MainGui::end_frame()
{
	ImGui::Render();
}

void MainGui::record(vk::raii::CommandBuffer const& commandBuffer)
{
	ImGui_ImplVulkan_RenderDrawData(ImGui::GetDrawData(), static_cast<VkCommandBuffer>(*commandBuffer));
}

void MainGui::update_swapchain(Swapchain const& swapchain)
{
	const auto colorFormat = swapchain.surface_format().format;
	const auto minImageCount = swapchain.min_image_count();
	const auto imageCount = static_cast<uint32_t>(swapchain.images().size());
	if (colorFormat == colorFormat_ && minImageCount == minImageCount_ && imageCount == imageCount_)
	{
		return;
	}
	if (minImageCount < 2)
	{
		throw std::runtime_error("The ImGui Vulkan backend requires at least two swapchain images");
	}

	// The backend caches the actual image count at initialization.
	if (ImGui::GetIO().BackendRendererUserData)
	{
		ImGui_ImplVulkan_Shutdown();
	}

	const auto vkColorFormat = static_cast<VkFormat>(colorFormat);
	ImGui_ImplVulkan_InitInfo initInfo{};
	initInfo.ApiVersion = VK_API_VERSION_1_3;
	initInfo.Instance = static_cast<VkInstance>(*vulkanContext_.instance());
	initInfo.PhysicalDevice = static_cast<VkPhysicalDevice>(*vulkanContext_.physical_device());
	initInfo.Device = static_cast<VkDevice>(*vulkanContext_.device());
	initInfo.QueueFamily = vulkanContext_.graphics_queue_family_index();
	initInfo.Queue = static_cast<VkQueue>(*vulkanContext_.graphics_queue());
	initInfo.DescriptorPoolSize = IMGUI_IMPL_VULKAN_MINIMUM_SAMPLED_IMAGE_POOL_SIZE;
	initInfo.MinImageCount = minImageCount;
	initInfo.ImageCount = imageCount;
	initInfo.UseDynamicRendering = true;
	initInfo.PipelineInfoMain.PipelineRenderingCreateInfo = {
		.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
		.colorAttachmentCount = 1,
		.pColorAttachmentFormats = &vkColorFormat,
		.depthAttachmentFormat = static_cast<VkFormat>(depthFormat_)
	};
	initInfo.CheckVkResultFn = [](VkResult result)
	{
		if (result < VK_SUCCESS)
		{
			throw std::runtime_error("ImGui Vulkan backend error: " + std::to_string(result));
		}
	};
	if (!ImGui_ImplVulkan_Init(&initInfo))
	{
		throw std::runtime_error("Failed to initialize the ImGui Vulkan backend");
	}

	colorFormat_ = colorFormat;
	minImageCount_ = minImageCount;
	imageCount_ = imageCount;
}
