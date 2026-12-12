#pragma once

#include <cstdint>

#include <glm/glm.hpp>
#include <vulkan/vulkan_raii.hpp>

struct FrameData
{
	uint32_t frameIndex;
	vk::Extent2D extent;
	glm::vec3 cameraPosition;
	glm::mat4 view;
	glm::mat4 projection;
};

class IModule
{
public:
	virtual ~IModule() = default;

	[[nodiscard]] bool is_visible() const { return visible_; }
	void set_visible(bool visible) { visible_ = visible; }

	// Called inside dynamic rendering after the frame slot's fence has signaled.
	virtual void record(vk::raii::CommandBuffer const& commandBuffer, FrameData const& frame) = 0;

	// Called after the device is idle and the swapchain has been recreated.
	virtual void recreate_pipeline() = 0;

private:
	bool visible_ = true;
};
