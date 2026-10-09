#include "RhiSystemPch.h"
#include "VulkanCommandList.h"

namespace keyh
{
	VulkanCommandList::VulkanCommandList(VkCommandBuffer commandBuffer, ECommandQueueType queueType)
		: IRhiCommandList(queueType)
		, _commandBuffer(commandBuffer)
	{
		KEYH_ASSERT(_commandBuffer != VK_NULL_HANDLE, "Vulkan command buffer must be valid when constructing a command list.");
	}

	void VulkanCommandList::begin()
	{
		if (_commandBuffer == VK_NULL_HANDLE)
			return;

		const VkResult resetResult = vkResetCommandBuffer(_commandBuffer, 0);
		if (resetResult != VK_SUCCESS)
		{
			KEYH_ASSERT_ARGS(false, "Failed to reset Vulkan command buffer before recording. VkResult: %d", resetResult);
			return;
		}

		VkCommandBufferBeginInfo beginInfo = {};
		beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
		const VkResult result = vkBeginCommandBuffer(_commandBuffer, &beginInfo);
		if (result != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to begin Vulkan command buffer recording. VkResult: %d", result);
	}

	void VulkanCommandList::end()
	{
		if (_commandBuffer == VK_NULL_HANDLE)
			return;

		const VkResult result = vkEndCommandBuffer(_commandBuffer);
		if (result != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to end Vulkan command buffer recording. VkResult: %d", result);
	}

	void VulkanCommandList::reset()
	{
		if (_commandBuffer == VK_NULL_HANDLE)
			return;

		const VkResult result = vkResetCommandBuffer(_commandBuffer, 0);
		if (result != VK_SUCCESS)
			KEYH_ASSERT_ARGS(false, "Failed to reset Vulkan command buffer. VkResult: %d", result);
	}

	void VulkanCommandList::setViewports(uint32, const RhiViewport*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan viewport recording is not implemented yet.");
	}

	void VulkanCommandList::setScissorRects(uint32, const RhiRect*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan scissor recording is not implemented yet.");
	}

	void VulkanCommandList::setSampler(uint32, IRhiSampler*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan sampler binding is not implemented yet.");
	}

	void VulkanCommandList::setPrimitiveTopology(EPrimitiveTopologyType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan primitive topology recording is not implemented yet.");
	}

	void VulkanCommandList::setPipeline(IRhiPipelineObject*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan pipeline binding is not implemented yet.");
	}

	void VulkanCommandList::setVertexBuffers(uint32, uint32, const RhiVertexBufferView*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan vertex buffer binding is not implemented yet.");
	}

	void VulkanCommandList::resourceBarrier(uint32, const RhiResourceBarrier*)
	{
		KEYH_ASSERT_DEV(false, "Vulkan resource barriers are not implemented yet.");
	}

	void VulkanCommandList::setRenderTargets(uint32, const RhiCpuDescriptorHandle*, RhiCpuDescriptorHandle)
	{
		KEYH_ASSERT_DEV(false, "Vulkan render target binding is not implemented yet.");
	}

	void VulkanCommandList::clearRenderTargetView(RhiCpuDescriptorHandle, const float[4])
	{
		KEYH_ASSERT_DEV(false, "Vulkan render target clearing is not implemented yet.");
	}

	void VulkanCommandList::clearDepthStencilView(RhiCpuDescriptorHandle, float, uint8_t)
	{
		KEYH_ASSERT_DEV(false, "Vulkan depth stencil clearing is not implemented yet.");
	}

	void VulkanCommandList::drawInstanced(uint32, uint32, uint32, uint32)
	{
		KEYH_ASSERT_DEV(false, "Vulkan draw recording is not implemented yet.");
	}

	void VulkanCommandList::drawIndexedInstanced(uint32, uint32, uint32, int32_t, uint32)
	{
		KEYH_ASSERT_DEV(false, "Vulkan indexed draw recording is not implemented yet.");
	}

	void VulkanCommandList::dispatch(uint32, uint32, uint32)
	{
		KEYH_ASSERT_DEV(false, "Vulkan dispatch recording is not implemented yet.");
	}
}
