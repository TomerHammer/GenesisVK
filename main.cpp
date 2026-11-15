#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

// Standard includes
#include <iostream>
#include <cstdlib>
#include <stdexcept>

#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>
#include <imgui.h>

#include <chrono>
#include <algorithm>
#include <memory>
#include <vector>

#include "renderer.h"
#include "swapchain.h"
#include "vulkan_context.h"
#include "window.h"
#include "camera.h"
#include "camera_controller.h"
#include "terrain.h"
#include "axes.h"
#include "main_gui.h"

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
		vulkanContext_.print_physical_device_properties();
		createLogicalDevice();
		swapchain_ = std::make_unique<Swapchain>(vulkanContext_, window_, surface_);
		createCommandPool();
		renderer_ = std::make_unique<Renderer>(vulkanContext_, *swapchain_, [this]()
			{
				for (auto const& module : modules_)
				{
					module->recreate_pipeline();
				}
				mainGui_->update_swapchain(*swapchain_);
			});
		const auto depthFormat = renderer_->depth_format();
		auto terrain = std::make_unique<Terrain>(vulkanContext_, *swapchain_,
			Renderer::MAX_FRAMES_IN_FLIGHT, depthFormat);
		terrain_ = terrain.get();
		modules_.push_back(std::move(terrain));
		// Axes are an overlay and draw after the scene.
		modules_.push_back(std::make_unique<Axes>(vulkanContext_, *swapchain_, depthFormat));
		mainGui_ = std::make_unique<MainGui>(window_, vulkanContext_, *swapchain_, depthFormat);
		window_.set_key_press_callback([this](int key) {
			if (key == GLFW_KEY_M)
			{
				menuOpen_ = !menuOpen_;
			}
		});
		set_framebuffer_resize_callback();
	}

	void recordScene(vk::raii::CommandBuffer const& commandBuffer, uint32_t frameIndex)
	{
		const auto extent = swapchain_->extent();
		const float aspectRatio = static_cast<float>(extent.width) / static_cast<float>(extent.height);
		const FrameData frame{
			.frameIndex = frameIndex,
			.extent = extent,
			.view = camera_.view_matrix(),
			.projection = camera_.projection_matrix(aspectRatio)
		};
		for (auto const& module : modules_)
		{
			module->record(commandBuffer, frame);
		}
		mainGui_->record(commandBuffer);
	}

	// command pool for graphics and presentation queue family
	void createCommandPool()
	{
		vulkanContext_.createCommandPool();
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
		bool wireframeKeyWasDown = false;
		while (!window_.should_close())
		{
			Window::sync();
			const bool wireframeKeyDown = window_.is_key_pressed(GLFW_KEY_F);
			if (wireframeKeyDown && !wireframeKeyWasDown)
			{
				terrain_->toggle_wireframe();
			}
			wireframeKeyWasDown = wireframeKeyDown;
			const auto currentFrameTime = std::chrono::steady_clock::now();
			const float deltaSeconds = std::min(std::chrono::duration<float>(currentFrameTime - previousFrameTime).count(), 0.1f);
			previousFrameTime = currentFrameTime;
			cameraController_.update(window_, camera_, deltaSeconds);
			mainGui_->begin_frame();
			if (menuOpen_)
			{
				ImGui::SetNextWindowPos(ImVec2(16.0f, 16.0f));
				if (ImGui::Begin("GenesisVK", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
				{
					ImGui::TextUnformatted("ImGui is running.");
				}
				ImGui::End();
			}
			mainGui_->end_frame();
			renderer_->draw_frame([this](vk::raii::CommandBuffer& commandBuffer, uint32_t frameIndex)
				{
					recordScene(commandBuffer, frameIndex);
				});
		}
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

	std::vector<std::unique_ptr<IModule>> modules_;
	Terrain* terrain_ = nullptr; // Owned by modules_.
	std::unique_ptr<Renderer> renderer_;
	std::unique_ptr<MainGui> mainGui_;
	bool menuOpen_ = true;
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
