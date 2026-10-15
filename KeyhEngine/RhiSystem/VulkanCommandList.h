#pragma once
#include "IRhiCommandList.h"

namespace keyh
{
	class VulkanCommandPool;
	class VulkanPipelineObject;

	class VulkanCommandList : public IRhiCommandList
	{
	public:
		VulkanCommandList(VkCommandBuffer commandBuffer, ECommandQueueType queueType);
		virtual ~VulkanCommandList() override = default;

	public:
		virtual void begin() override;
		virtual void end() override;
		virtual void reset() override;

	public:
		virtual void setViewports(const RhiViewport* viewports, uint32 count) override;
		virtual void setScissorRects(const RhiRect* rects, uint32 count) override;
		virtual void setSampler(IRhiSampler* sampler, uint32 slot) override;
		virtual void setPrimitiveTopology(EPrimitiveTopologyType topology) override;
		virtual void setPipeline(IRhiPipelineObject* pipeline) override;
		virtual void setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count) override;
		virtual void setIndexBuffer(const RhiIndexBufferView* view) override;
		virtual void resourceBarrier(const RhiResourceBarrier* barriers, uint32 count) override;
		virtual void setRenderTargets(const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle, uint32 rtvCount) override;
		virtual void clearRenderTargetView(RhiCpuDescriptorHandle rtvHandle, const float colorRgba[4]) override;
		virtual void clearDepthStencilView(RhiCpuDescriptorHandle dsvHandle, float depth, uint8_t stencil) override;
		virtual void drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) override;
		virtual void drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation) override;
		virtual void dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ) override;

	public:
		inline VkCommandBuffer getNativeCommandBuffer() const { return _commandBuffer; }

	private:
		VkCommandBuffer _commandBuffer = VK_NULL_HANDLE;
		ERhiPipelineType _boundPipelineType = ERhiPipelineType::Count;
	};
}
