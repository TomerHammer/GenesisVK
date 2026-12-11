#pragma once

#include "buffer.h"
#include "graphics_pipeline.h"
#include "igui.h"
#include "module.h"

class Axes final : public IModule, public IGui
{
public:
	Axes(VulkanContext const& vulkanContext, Swapchain const& swapchain, vk::Format depthFormat);
	void set_line_length(float length) { line_length_ = length; }

	void record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame) override;
	void recreate_pipeline() override;
	void draw_controls() override;

private:
	Buffer vertexBuffer_;
	GraphicsPipeline pipeline_;
	float line_length_{1.0f};
};
