#include "RhiSystemPch.h"
#include "VulkanCommandList.h"
#include "VulkanBuffer.h"
#include "VulkanTexture.h"
#include "VulkanRhiConvert.h"
#include "VulkanPipelineObject.h"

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
		_boundPipeline = nullptr;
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

	void VulkanCommandList::setSampler(IRhiSampler* sampler, uint32)
	{
		if (sampler == nullptr || _boundPipeline == nullptr || _boundPipeline->getShaderReflectLayout().containsBinding(EDescriptorType::Sampler, sampler->getDesc()._shaderRegister, sampler->getDesc()._registerSpace) == false)
			KEYH_ASSERT(false, "Sampler binding must match a sampler declared in the currently bound shader layout.");
		else
			KEYH_ASSERT_DEV(false, "Vulkan sampler binding is not implemented yet.");
	}

	void VulkanCommandList::setPrimitiveTopology(EPrimitiveTopologyType)
	{
		KEYH_ASSERT_DEV(false, "Vulkan primitive topology recording is not implemented yet.");
	}

	void VulkanCommandList::setPipeline(IRhiPipelineObject* pipeline)
	{
		if (_commandBuffer == VK_NULL_HANDLE || pipeline == nullptr || pipeline->isValid() == false)
		{
			KEYH_ASSERT(false, "A valid pipeline and command buffer are required for Vulkan pipeline binding.");
			return;
		}
		if (pipeline->getType() == ERhiPipelineType::Graphics && _queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Vulkan graphics pipelines can only be bound on a Direct command list.");
			return;
		}
		if (pipeline->getType() == ERhiPipelineType::Compute && _queueType != ECommandQueueType::Direct && _queueType != ECommandQueueType::Compute)
		{
			KEYH_ASSERT(false, "Vulkan compute pipelines can only be bound on a Direct or Compute command list.");
			return;
		}

		const VulkanPipelineObject* vulkanPipeline = static_cast<const VulkanPipelineObject*>(pipeline);
		_boundPipeline = pipeline;
		vkCmdBindPipeline(_commandBuffer, vulkanPipeline->getType() == ERhiPipelineType::Graphics ? VK_PIPELINE_BIND_POINT_GRAPHICS : VK_PIPELINE_BIND_POINT_COMPUTE, vulkanPipeline->getNativePipeline());
	}

	void VulkanCommandList::setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count)
	{
		if (count == 0)
			return;
		if (_queueType != ECommandQueueType::Direct || _commandBuffer == VK_NULL_HANDLE || views == nullptr || count > UINT32_MAX - startSlot)
		{
			KEYH_ASSERT(false, "Valid vertex buffer data and a Direct Vulkan command list are required for vertex buffer binding.");
			return;
		}

		Vector<VkBuffer> buffers;
		Vector<VkDeviceSize> offsets;
		buffers.resize(count);
		offsets.resize(count);
		for (uint32 viewIndex = 0; viewIndex < count; ++viewIndex)
		{
			if (views[viewIndex]._buffer == nullptr)
			{
				KEYH_ASSERT(false, "Vulkan vertex buffer views must reference an RHI buffer.");
				return;
			}
			const VulkanBuffer* buffer = static_cast<const VulkanBuffer*>(views[viewIndex]._buffer);
			const uint64 bufferSize = buffer->getDesc()._width;
			if (buffer->getNativeBuffer() == VK_NULL_HANDLE || views[viewIndex]._sizeInBytes == 0 || views[viewIndex]._strideInBytes == 0 || views[viewIndex]._offsetInBytes > bufferSize || views[viewIndex]._sizeInBytes > bufferSize - views[viewIndex]._offsetInBytes)
			{
				KEYH_ASSERT(false, "Vulkan vertex buffer view must reference a valid buffer range with nonzero size and stride.");
				return;
			}
			buffers[viewIndex] = buffer->getNativeBuffer();
			offsets[viewIndex] = views[viewIndex]._offsetInBytes;
		}
		vkCmdBindVertexBuffers(_commandBuffer, startSlot, count, buffers.data(), offsets.data());
	}

	void VulkanCommandList::setIndexBuffer(const RhiIndexBufferView* view)
	{
		KEYH_ASSERT_DEV(view != nullptr, "An index buffer view is required to bind an index buffer.");
		if (view == nullptr)
			return;
		if (_queueType != ECommandQueueType::Direct || _commandBuffer == VK_NULL_HANDLE || view->_buffer == nullptr || view->_sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Index buffer binding requires a Direct command list and a valid buffer view.");
			return;
		}

		const VulkanBuffer* buffer = static_cast<const VulkanBuffer*>(view->_buffer);
		const uint64 bufferSize = buffer->getDesc()._width;
		const uint32 indexSize = view->_format == EIndexFormat::UInt16 ? sizeof(uint16) : sizeof(uint32);
		if (buffer->getNativeBuffer() == VK_NULL_HANDLE || view->_offsetInBytes > bufferSize || view->_sizeInBytes > bufferSize - view->_offsetInBytes || view->_offsetInBytes % indexSize != 0 || view->_sizeInBytes % indexSize != 0)
		{
			KEYH_ASSERT(false, "Index buffer view must fit the buffer and align to the selected index format.");
			return;
		}

		vkCmdBindIndexBuffer(_commandBuffer, buffer->getNativeBuffer(), view->_offsetInBytes, toVulkanIndexType(view->_format));
	}

	void VulkanCommandList::resourceBarrier(const RhiResourceBarrier* barriers, uint32 count)
	{
		if (count == 0)
			return;
		if (_commandBuffer == VK_NULL_HANDLE || barriers == nullptr)
		{
			KEYH_ASSERT(false, "Valid Vulkan command buffer and barrier data are required to record resource barriers.");
			return;
		}

		Vector<VkMemoryBarrier> memoryBarriers;
		Vector<VkBufferMemoryBarrier> bufferBarriers;
		Vector<VkImageMemoryBarrier> imageBarriers;
		for (uint32 barrierIndex = 0; barrierIndex < count; ++barrierIndex)
		{
			const RhiResourceBarrier& barrier = barriers[barrierIndex];
			if (barrier._type != EResourceBarrierType::Transition)
			{
				KEYH_ASSERT(false, "Vulkan currently supports transition resource barriers only.");
				return;
			}

			if (barrier._transition._target == EResourceBarrierTarget::Buffer)
			{
				VulkanBuffer* buffer = barrier._transition._buffer == nullptr ? nullptr : static_cast<VulkanBuffer*>(barrier._transition._buffer);
				if (buffer == nullptr || buffer->getNativeBuffer() == VK_NULL_HANDLE)
				{
					KEYH_ASSERT(false, "Vulkan buffer transition requires a valid Vulkan buffer resource.");
					return;
				}
				VkBufferMemoryBarrier& nativeBarrier = bufferBarriers.emplace_back();
				nativeBarrier.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
				nativeBarrier.srcAccessMask = toVulkanAccessFlags(barrier._transition._stateBefore);
				nativeBarrier.dstAccessMask = toVulkanAccessFlags(barrier._transition._stateAfter);
				nativeBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				nativeBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				nativeBarrier.buffer = buffer->getNativeBuffer();
				nativeBarrier.offset = 0;
				nativeBarrier.size = VK_WHOLE_SIZE;
			}
			else
			{
				VulkanTexture* texture = barrier._transition._texture == nullptr ? nullptr : static_cast<VulkanTexture*>(barrier._transition._texture);
				if (texture == nullptr || texture->getNativeImage() == VK_NULL_HANDLE)
				{
					KEYH_ASSERT(false, "Vulkan texture transition requires a valid Vulkan image resource.");
					return;
				}
				const RhiTextureDesc& textureDesc = texture->getDesc();
				VkImageMemoryBarrier& nativeBarrier = imageBarriers.emplace_back();
				nativeBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
				nativeBarrier.srcAccessMask = toVulkanAccessFlags(barrier._transition._stateBefore);
				nativeBarrier.dstAccessMask = toVulkanAccessFlags(barrier._transition._stateAfter);
				nativeBarrier.oldLayout = texture->markInitialLayoutTransition()
					? VK_IMAGE_LAYOUT_UNDEFINED
					: toVulkanImageLayout(barrier._transition._stateBefore);
				nativeBarrier.newLayout = toVulkanImageLayout(barrier._transition._stateAfter);
				nativeBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				nativeBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
				nativeBarrier.image = texture->getNativeImage();
				nativeBarrier.subresourceRange.aspectMask = toVulkanImageAspectFlags(textureDesc._resourceFlags);
				if (barrier._transition._subresource == kInvalidUint32)
				{
					nativeBarrier.subresourceRange.baseMipLevel = 0;
					nativeBarrier.subresourceRange.levelCount = textureDesc._mipLevels;
					nativeBarrier.subresourceRange.baseArrayLayer = 0;
					nativeBarrier.subresourceRange.layerCount = textureDesc._dimension == EResourceDimension::Texture2D ? textureDesc._depthOrArraySize : 1;
				}
				else
				{
					const uint32 mipLevel = barrier._transition._subresource % textureDesc._mipLevels;
					const uint32 arrayLayer = barrier._transition._subresource / textureDesc._mipLevels;
					const uint32 arrayLayerCount = textureDesc._dimension == EResourceDimension::Texture2D ? textureDesc._depthOrArraySize : 1;
					if (mipLevel >= textureDesc._mipLevels || arrayLayer >= arrayLayerCount)
					{
						KEYH_ASSERT(false, "Texture barrier subresource index is outside the texture mip and layer range.");
						return;
					}
					nativeBarrier.subresourceRange.baseMipLevel = mipLevel;
					nativeBarrier.subresourceRange.levelCount = 1;
					nativeBarrier.subresourceRange.baseArrayLayer = arrayLayer;
					nativeBarrier.subresourceRange.layerCount = 1;
				}
			}
		}

		const VkPipelineStageFlags pipelineStages = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
		vkCmdPipelineBarrier(
			_commandBuffer,
			pipelineStages,
			pipelineStages,
			0,
			static_cast<uint32>(memoryBarriers.size()), memoryBarriers.empty() ? nullptr : memoryBarriers.data(),
			static_cast<uint32>(bufferBarriers.size()), bufferBarriers.empty() ? nullptr : bufferBarriers.data(),
			static_cast<uint32>(imageBarriers.size()), imageBarriers.empty() ? nullptr : imageBarriers.data());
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
		if (_boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Graphics)
		{
			KEYH_ASSERT(false, "A graphics pipeline must be bound before issuing a draw command.");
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
		if (_boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Graphics)
		{
			KEYH_ASSERT(false, "A graphics pipeline must be bound before issuing an indexed draw command.");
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
		if (_boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Compute)
		{
			KEYH_ASSERT(false, "A compute pipeline must be bound before issuing a dispatch command.");
			return;
		}
		if (_commandBuffer != VK_NULL_HANDLE)
			vkCmdDispatch(_commandBuffer, threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}
}

