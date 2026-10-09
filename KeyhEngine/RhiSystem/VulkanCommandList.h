#pragma once
#include "IRhiCommandList.h"

namespace keyh
{
	class VulkanCommandPool;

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
		virtual void setViewports(uint32 count, const RhiViewport* viewports) override;
		virtual void setScissorRects(uint32 count, const RhiRect* rects) override;
		virtual void setSampler(uint32 slot, IRhiSampler* sampler) override;
		virtual void setPrimitiveTopology(EPrimitiveTopologyType topology) override;
		virtual void setPipeline(IRhiPipelineObject* pipeline) override;
		virtual void setVertexBuffers(uint32 startSlot, uint32 count, const RhiVertexBufferView* views) override;
		virtual void resourceBarrier(uint32 count, const RhiResourceBarrier* barriers) override;
		virtual void setRenderTargets(uint32 rtvCount, const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle) override;
		virtual void clearRenderTargetView(RhiCpuDescriptorHandle rtvHandle, const float colorRgba[4]) override;
		virtual void clearDepthStencilView(RhiCpuDescriptorHandle dsvHandle, float depth, uint8_t stencil) override;
		virtual void drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) override;
		virtual void drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation) override;
		virtual void dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ) override;

	public:
		inline VkCommandBuffer getNativeCommandBuffer() const { return _commandBuffer; }

	private:
		VkCommandBuffer _commandBuffer = VK_NULL_HANDLE;
	};
}
