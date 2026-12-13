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

struct FrameUniform
{
	Buffer buffer;
	void* mapped;
};

struct TerrainChunk
{
	float sideLength;
	uint32_t patchesPerSide;
};

class Terrain final : public IModule, public IGui
{
public:
	Terrain(VulkanContext const& vulkanContext, Swapchain const& swapchain,
		uint32_t framesInFlight, vk::Format depthFormat);

	void record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame) override;
	void recreate_pipeline() override;
	void draw_controls() override;

	float feature_size() const { return feature_size_; }
	float height_scale() const { return height_scale_; }

private:

	Buffer upload_chunk_data(TerrainChunk const& chunk) const;

	VulkanContext const& vulkanContext_;
	TerrainChunk chunk_{ 512.0f, 32};
	Buffer vertexBuffer_;
	std::vector<FrameUniform> frameUniforms_;
	DescriptorSetManager descriptors_;
	GraphicsPipeline pipeline_;
	std::optional<GraphicsPipeline> wireframePipeline_;

	float feature_size_{ 128.0f };
	float height_scale_{ 24.0f };

	bool wireframeEnabled_ = false;

};
