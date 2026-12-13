#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

// Standard includes
#include <iostream>
#include <cstdlib>
#include <stdexcept>

#include <vulkan/vulkan_raii.hpp>
#include <glm/glm.hpp>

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
#include "menu.h"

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
		terrain_ = std::make_shared<Terrain>(vulkanContext_, *swapchain_,
			Renderer::MAX_FRAMES_IN_FLIGHT, depthFormat);
		auto axes = std::make_shared<Axes>(vulkanContext_, *swapchain_, depthFormat);

		// Add GUI modules to the menu 
		menu_.add_gui(*terrain_);
		menu_.add_gui(*axes);
		menu_.add_gui(cameraController_);

		modules_.push_back(terrain_);
		// Axes are an overlay and draw after the scene.
		modules_.push_back(std::move(axes));
		mainGui_ = std::make_unique<MainGui>(window_, vulkanContext_, *swapchain_, depthFormat);
		window_.set_key_press_callback([this](int key) {
			if (key == GLFW_KEY_M)
			{
				menu_.toggle();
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
			.cameraPosition = camera_.position(),
			.view = camera_.view_matrix(),
			.projection = camera_.projection_matrix(aspectRatio)
		};
		for (auto const& module : modules_)
		{
			if (module->is_visible())
			{
				module->record(commandBuffer, frame);
			}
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
		while (!window_.should_close())
		{
			Window::sync();
			const auto currentFrameTime = std::chrono::steady_clock::now();
			const float deltaSeconds = std::min(std::chrono::duration<float>(currentFrameTime - previousFrameTime).count(), 0.1f);
			previousFrameTime = currentFrameTime;
			const float featureSize = terrain_->feature_size();
			const float heightScale = terrain_->height_scale();
			cameraController_.update(window_, camera_, deltaSeconds, featureSize, heightScale);
			mainGui_->begin_frame();
			menu_.draw(camera_);
			
			// conservatively clamp the camera to the ground if the terrain parameters have changed since the last frame
			// to avoid the camera being stuck below the terrain.
			if (featureSize != terrain_->feature_size() || heightScale != terrain_->height_scale())
			{
				CameraController::clamp_to_ground(camera_, terrain_->feature_size(), terrain_->height_scale());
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

	Menu menu_;
	std::shared_ptr<Terrain> terrain_;
	std::vector<std::shared_ptr<IModule>> modules_;
	std::unique_ptr<Renderer> renderer_;
	std::unique_ptr<MainGui> mainGui_;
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
