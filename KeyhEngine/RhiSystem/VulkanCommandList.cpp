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

	void VulkanCommandList::setViewports(const RhiViewport* viewports, uint32 count)
	{
		if (_commandBuffer == VK_NULL_HANDLE || count == 0 || viewports == nullptr)
		{
			KEYH_ASSERT_DEV(count == 0 || viewports != nullptr, "Viewport data must be valid when setting one or more Vulkan viewports.");
			return;
		}

		Vector<VkViewport> nativeViewports;
		nativeViewports.resize(count);
		for (uint32 viewportIndex = 0; viewportIndex < count; ++viewportIndex)
		{
			const RhiViewport& viewport = viewports[viewportIndex];
			VkViewport& nativeViewport = nativeViewports[viewportIndex];
			nativeViewport.x = viewport.x;
			nativeViewport.y = viewport.y;
			nativeViewport.width = viewport.width;
			nativeViewport.height = viewport.height;
			nativeViewport.minDepth = viewport.minDepth;
			nativeViewport.maxDepth = viewport.maxDepth;
		}
		vkCmdSetViewport(_commandBuffer, 0, count, nativeViewports.data());
	}

	void VulkanCommandList::setScissorRects(const RhiRect* rects, uint32 count)
	{
		if (_commandBuffer == VK_NULL_HANDLE || count == 0 || rects == nullptr)
		{
			KEYH_ASSERT_DEV(count == 0 || rects != nullptr, "Scissor rectangle data must be valid when setting one or more Vulkan scissors.");
			return;
		}

		Vector<VkRect2D> nativeRects;
		nativeRects.resize(count);
		for (uint32 rectIndex = 0; rectIndex < count; ++rectIndex)
		{
			const RhiRect& rect = rects[rectIndex];
			KEYH_ASSERT(rect.right >= rect.left && rect.bottom >= rect.top, "Scissor rectangles must have non-negative extents.");
			VkRect2D& nativeRect = nativeRects[rectIndex];
			nativeRect.offset.x = rect.left;
			nativeRect.offset.y = rect.top;
			nativeRect.extent.width = static_cast<uint32>(rect.right - rect.left);
			nativeRect.extent.height = static_cast<uint32>(rect.bottom - rect.top);
		}
		vkCmdSetScissor(_commandBuffer, 0, count, nativeRects.data());
	}

	void VulkanCommandList::setSampler(IRhiSampler*, uint32)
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

	void VulkanCommandList::setVertexBuffers(const RhiVertexBufferView*, uint32, uint32)
	{
		KEYH_ASSERT_DEV(false, "Vulkan vertex buffer binding is not implemented yet.");
	}

	void VulkanCommandList::resourceBarrier(const RhiResourceBarrier*, uint32)
	{
		KEYH_ASSERT_DEV(false, "Vulkan resource barriers are not implemented yet.");
	}

	void VulkanCommandList::setRenderTargets(const RhiCpuDescriptorHandle*, RhiCpuDescriptorHandle, uint32)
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

	void VulkanCommandList::drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Draw commands require a Direct command list.");
			return;
		}
		if (_commandBuffer != VK_NULL_HANDLE)
			vkCmdDraw(_commandBuffer, vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void VulkanCommandList::drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Indexed draw commands require a Direct command list.");
			return;
		}
		if (_commandBuffer != VK_NULL_HANDLE)
			vkCmdDrawIndexed(_commandBuffer, indexCountPerInstance, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
	}

	void VulkanCommandList::dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ)
	{
		if (_queueType != ECommandQueueType::Direct && _queueType != ECommandQueueType::Compute)
		{
			KEYH_ASSERT(false, "Dispatch commands require a Direct or Compute command list.");
			return;
		}
		if (_commandBuffer != VK_NULL_HANDLE)
			vkCmdDispatch(_commandBuffer, threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}
}
