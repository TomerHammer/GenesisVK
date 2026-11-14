#pragma once

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

#include "buffer.h"
#include "descriptor_set_manager.h"
#include "graphics_pipeline.h"

class Terrain
{
public:
	Terrain(VulkanContext const& vulkanContext, Swapchain const& swapchain, uint32_t framesInFlight);

	// Called inside the rendering scope after the renderer has waited on this frame slot.
	void record(vk::raii::CommandBuffer const& commandBuffer, uint32_t frameIndex,
		glm::mat4 const& view, glm::mat4 const& projection);
	void recreate_pipeline();

private:
	struct FrameUniform
	{
		Buffer buffer;
		void* mapped;
	};

	Buffer vertexBuffer_;
	Buffer indexBuffer_;
	std::vector<FrameUniform> frameUniforms_;
	DescriptorSetManager descriptors_;
	GraphicsPipeline pipeline_;
};
