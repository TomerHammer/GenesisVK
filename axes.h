#pragma once

#include "buffer.h"
#include "graphics_pipeline.h"
#include "module.h"

class Axes final : public IModule
{
public:
	Axes(VulkanContext const& vulkanContext, Swapchain const& swapchain, vk::Format depthFormat);

	void record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame) override;
	void recreate_pipeline() override;

private:
	Buffer vertexBuffer_;
	GraphicsPipeline pipeline_;
};
