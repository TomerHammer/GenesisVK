#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include <glm/glm.hpp>

#include "buffer.h"
#include "descriptor_set_manager.h"
#include "graphics_pipeline.h"
#include "module.h"
#include "igui.h"

class Terrain final : public IModule, public IGui
{
public:
	Terrain(VulkanContext const& vulkanContext, Swapchain const& swapchain,
		uint32_t framesInFlight, vk::Format depthFormat);

	void record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame) override;
	void recreate_pipeline() override;
	void draw_controls() override;

private:
	struct FrameUniform
	{
		Buffer buffer;
		void* mapped;
	};

	Buffer vertexBuffer_;
	std::vector<FrameUniform> frameUniforms_;
	DescriptorSetManager descriptors_;
	GraphicsPipeline pipeline_;
	std::optional<GraphicsPipeline> wireframePipeline_;
	bool wireframeEnabled_ = false;
};
