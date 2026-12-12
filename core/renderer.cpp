#define VULKAN_HPP_NO_STRUCT_CONSTRUCTORS
#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS

#include "renderer.h"

#include <cassert>
#include <limits>
#include <stdexcept>
#include <utility>

#include "scene_colors.h"
#include "swapchain.h"
#include "vulkan_context.h"

Renderer::Renderer(VulkanContext const& vulkanContext, Swapchain& swapchain, SwapchainRecreatedCallback onSwapchainRecreated)
	: vulkanContext_(vulkanContext), swapchain_(swapchain), onSwapchainRecreated_(std::move(onSwapchainRecreated)),
	  depthFormat_(DepthAttachment::choose_depth_format(vulkanContext))
{
	create_command_buffers();
	create_sync_objects();
	create_depth_attachments();
}

void Renderer::create_depth_attachments()
{
	std::vector<DepthAttachment> attachments;
	attachments.reserve(MAX_FRAMES_IN_FLIGHT);
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
	{
		attachments.emplace_back(vulkanContext_, swapchain_.extent(), depthFormat_);
	}
	depthAttachments_.swap(attachments);
}

void Renderer::create_command_buffers()
{
	vk::CommandBufferAllocateInfo allocateInfo{
		.commandPool = vulkanContext_.command_pool(),
		.level = vk::CommandBufferLevel::ePrimary,
		.commandBufferCount = MAX_FRAMES_IN_FLIGHT
	};
	commandBuffers_ = std::move(vk::raii::CommandBuffers(vulkanContext_.device(), allocateInfo));
}

void Renderer::create_sync_objects()
{
	assert(imageAvailableSemaphores_.empty() && renderFinishedSemaphores_.empty() && inFlightFences_.empty());
	for (size_t i = 0; i < swapchain_.images().size(); ++i)
	{
		renderFinishedSemaphores_.emplace_back(vulkanContext_.device(), vk::SemaphoreCreateInfo{});
	}
	for (uint32_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
	{
		imageAvailableSemaphores_.emplace_back(vulkanContext_.device(), vk::SemaphoreCreateInfo{});
		inFlightFences_.emplace_back(vulkanContext_.device(), vk::FenceCreateInfo{ .flags = vk::FenceCreateFlagBits::eSignaled });
	}
}

void Renderer::notify_framebuffer_resized()
{
	framebufferResized_ = true;
}

void Renderer::recreate_swapchain()
{
	if (!swapchain_.recreate())
	{
		return;
	}
	create_depth_attachments();

	// These semaphores are indexed by swapchain image, so match them to the new image count.
	renderFinishedSemaphores_.clear();
	for (size_t i = 0; i < swapchain_.images().size(); ++i)
	{
		renderFinishedSemaphores_.emplace_back(vulkanContext_.device(), vk::SemaphoreCreateInfo{});
	}

	if (onSwapchainRecreated_)
	{
		onSwapchainRecreated_();
	}
	framebufferResized_ = false;
}

void Renderer::draw_frame(SceneRecorder const& recordScene)
{
	const auto fenceResult = vulkanContext_.device().waitForFences(*inFlightFences_[frameIndex_], vk::True, std::numeric_limits<uint64_t>::max());
	if (fenceResult != vk::Result::eSuccess)
	{
		throw std::runtime_error("Failed to wait for draw fence");
	}

	auto [result, imageIndex] = swapchain_.handle().acquireNextImage(
		std::numeric_limits<uint64_t>::max(), *imageAvailableSemaphores_[frameIndex_], nullptr);
	if (result == vk::Result::eErrorOutOfDateKHR)
	{
		recreate_swapchain();
		return;
	}
	if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
	{
		assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
		throw std::runtime_error("Failed to acquire swapchain image");
	}
	const bool acquiredSuboptimalImage = result == vk::Result::eSuboptimalKHR;

	vulkanContext_.device().resetFences(*inFlightFences_[frameIndex_]);
	record_command_buffer(imageIndex, recordScene);

	const vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);
	const vk::SubmitInfo submitInfo{
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*imageAvailableSemaphores_[frameIndex_],
		.pWaitDstStageMask = &waitDestinationStageMask,
		.commandBufferCount = 1,
		.pCommandBuffers = &*commandBuffers_[frameIndex_],
		.signalSemaphoreCount = 1,
		.pSignalSemaphores = &*renderFinishedSemaphores_[imageIndex]
	};
	vulkanContext_.graphics_queue().submit(submitInfo, *inFlightFences_[frameIndex_]);

	const vk::PresentInfoKHR presentInfo{
		.waitSemaphoreCount = 1,
		.pWaitSemaphores = &*renderFinishedSemaphores_[imageIndex],
		.swapchainCount = 1,
		.pSwapchains = &*swapchain_.handle(),
		.pImageIndices = &imageIndex
	};
	result = vulkanContext_.graphics_queue().presentKHR(presentInfo);
	if (result == vk::Result::eErrorOutOfDateKHR || result == vk::Result::eSuboptimalKHR || acquiredSuboptimalImage || framebufferResized_)
	{
		recreate_swapchain();
	}
	else if (result != vk::Result::eSuccess)
	{
		throw std::runtime_error("Failed to present swapchain image");
	}

	frameIndex_ = (frameIndex_ + 1) % MAX_FRAMES_IN_FLIGHT;
}

void Renderer::transition_image_layout(vk::raii::CommandBuffer& commandBuffer, uint32_t imageIndex,
	vk::ImageLayout oldLayout, vk::ImageLayout newLayout,
	vk::AccessFlags2 srcAccessMask, vk::AccessFlags2 dstAccessMask,
	vk::PipelineStageFlags2 srcStageMask, vk::PipelineStageFlags2 dstStageMask)
{
	const vk::ImageMemoryBarrier2 barrier{
		.srcStageMask = srcStageMask,
		.srcAccessMask = srcAccessMask,
		.dstStageMask = dstStageMask,
		.dstAccessMask = dstAccessMask,
		.oldLayout = oldLayout,
		.newLayout = newLayout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = swapchain_.images()[imageIndex],
		.subresourceRange = {
			.aspectMask = vk::ImageAspectFlagBits::eColor,
			.baseMipLevel = 0,
			.levelCount = 1,
			.baseArrayLayer = 0,
			.layerCount = 1
		}
	};
	const vk::DependencyInfo dependencyInfo{
		.dependencyFlags = {},
		.imageMemoryBarrierCount = 1,
		.pImageMemoryBarriers = &barrier
	};
	commandBuffer.pipelineBarrier2(dependencyInfo);
}

void Renderer::record_command_buffer(uint32_t imageIndex, SceneRecorder const& recordScene)
{
	auto& commandBuffer = commandBuffers_[frameIndex_];
	commandBuffer.begin(vk::CommandBufferBeginInfo{});
	transition_image_layout(commandBuffer, imageIndex, vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::AccessFlagBits2::eNone, vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eColorAttachmentOutput);

	// The frame fence protects reuse. Each rendering scope clears the previous depth contents.
	const auto& depth = depthAttachments_[frameIndex_];
	constexpr auto depthLayout = vk::ImageLayout::eDepthStencilAttachmentOptimal;
	const vk::ImageMemoryBarrier2 depthBarrier{
		.dstStageMask = vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		.dstAccessMask = vk::AccessFlagBits2::eDepthStencilAttachmentRead | vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		.oldLayout = vk::ImageLayout::eUndefined,
		.newLayout = depthLayout,
		.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
		.image = depth.image(),
		.subresourceRange = {.aspectMask = vk::ImageAspectFlagBits::eDepth, .levelCount = 1, .layerCount = 1}
	};
	commandBuffer.pipelineBarrier2(vk::DependencyInfo{.imageMemoryBarrierCount = 1, .pImageMemoryBarriers = &depthBarrier});

	// The scene background color is used for both the clear color and the fog color.
	constexpr std::array<float,4> scene_background_color = {sceneBackgroundColor.x, sceneBackgroundColor.y, sceneBackgroundColor.z, sceneBackgroundColor.w};
	constexpr vk::ClearValue clearColor = vk::ClearColorValue{scene_background_color};
	const vk::RenderingAttachmentInfo attachmentInfo{
		.imageView = swapchain_.image_views()[imageIndex],
		.imageLayout = vk::ImageLayout::eColorAttachmentOptimal,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eStore,
		.clearValue = clearColor
	};
	const vk::RenderingAttachmentInfo depthAttachmentInfo{
		.imageView = depth.view(),
		.imageLayout = depthLayout,
		.loadOp = vk::AttachmentLoadOp::eClear,
		.storeOp = vk::AttachmentStoreOp::eDontCare,
		.clearValue = vk::ClearDepthStencilValue{1.0f, 0}
	};
	const vk::RenderingInfo renderingInfo{
		.renderArea = vk::Rect2D{ {0, 0}, swapchain_.extent() },
		.layerCount = 1,
		.colorAttachmentCount = 1,
		.pColorAttachments = &attachmentInfo,
		.pDepthAttachment = &depthAttachmentInfo
	};
	commandBuffer.beginRendering(renderingInfo);
	recordScene(commandBuffer, frameIndex_);
	commandBuffer.endRendering();

	transition_image_layout(commandBuffer, imageIndex, vk::ImageLayout::eColorAttachmentOptimal,
		vk::ImageLayout::ePresentSrcKHR,
		vk::AccessFlagBits2::eColorAttachmentWrite, vk::AccessFlagBits2::eNone,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput, vk::PipelineStageFlagBits2::eNone);
	commandBuffer.end();
}
