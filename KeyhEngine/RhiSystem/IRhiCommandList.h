#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiSampler;
	struct RhiResourceTransition;
	class IRhiPipelineObject;
	class IRhiBuffer;
	class IRhiTexture;
	struct RhiTextureFootprint;

	class IRhiCommandList
	{
	public:
		IRhiCommandList(ECommandQueueType queueType)
			: _queueType(queueType)
		{}
		virtual ~IRhiCommandList() = default;

	public:
		virtual void begin() = 0;
		virtual void end() = 0;
		virtual void reset() = 0;

	public:
		virtual void setViewports(const RhiViewport* viewports, uint32 count) = 0;
		virtual void setScissorRects(const RhiRect* rects, uint32 count) = 0;
		virtual void setPrimitiveTopology(EPrimitiveTopologyType topology) = 0;

	public:
		virtual void setPipeline(const IRhiPipelineObject* pipeline) = 0;
		virtual void setPushConstants(uint32 rootParameterIndex, const void* data, uint32 sizeInBytes) = 0;
		virtual void setPipelineResourceBuffer(
			uint32 slot
			, IRhiBuffer* buffer
			, EResourceStateFlag targetResourceState = EResourceStateFlag::Common
			, EResourceStateFlag recoverResourceState = EResourceStateFlag::Common
			, uint64 offsetInBytes = 0
		) = 0;

	public:
		virtual void setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count) = 0;
		virtual void setIndexBuffer(const RhiIndexBufferView* view) = 0;
		virtual void copyBuffer(IRhiBuffer* destination, uint64 destinationOffset, IRhiBuffer* source, uint64 sourceOffset, uint64 sizeInBytes) = 0;
		virtual void copyBufferToTexture(IRhiTexture* destination, uint32 subresource, IRhiBuffer* source, const RhiTextureFootprint& footprint) = 0;

	public:
		virtual void transitionResources(const RhiResourceTransition* transitions, uint32 count) = 0;
		virtual void unorderedAccessBarrier(IRhiBuffer* const* buffers, uint32 count) = 0;

	public:
		virtual void setRenderTargets(const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle, uint32 rtvCount) = 0;
		virtual void clearRenderTargetView(RhiCpuDescriptorHandle rtvHandle, const float colorRgba[4]) = 0;
		virtual void clearDepthStencilView(RhiCpuDescriptorHandle dsvHandle, float depth, uint8_t stencil) = 0;

	public:
		virtual void drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) = 0;
		virtual void drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation) = 0;

	public:
		virtual void dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ) = 0;
		virtual void dispatchIndirect(IRhiBuffer* arguments, uint64 offsetInBytes = 0) = 0;
		virtual void drawIndexedIndirect(IRhiBuffer* arguments, uint64 offsetInBytes = 0,
			uint32 drawCount = 1, uint32 argumentStrideInBytes = sizeof(RhiIndirectDrawIndexedArguments)) = 0;

	public:
		inline ECommandQueueType getQueueType() const { return _queueType; }

	protected:
		struct ResourceStateRecovery
		{
			IRhiBuffer* _buffer = nullptr;
			EResourceStateFlag _state = EResourceStateFlag::Common;
		};
		Vector<ResourceStateRecovery> _resourceStateRecoveries;

		bool trackResourceStateRecovery(IRhiBuffer* buffer, EResourceStateFlag state);
		void recoverResourceStates();

	protected:
		ECommandQueueType _queueType;

	protected:
		const IRhiPipelineObject* _boundPipeline = nullptr;
	};
}
