#pragma once
#include "IRhiCommandList.h"

namespace keyh
{
	class D3D12GlobalResourceHeap;
	class D3D12Device;

	class D3D12CommandList : public IRhiCommandList
	{
	public:
		D3D12CommandList(
			D3D12Device* device
			, D3D12GlobalResourceHeap* cbvSrvUavHeap
			, D3D12GlobalResourceHeap* samplerHeap
			, ECommandQueueType queueType
		);
		~D3D12CommandList() override = default;

	public:
		virtual void begin() override;
		virtual void end() override;
		virtual void reset() override;

	public:
		virtual void setViewports(const RhiViewport* viewports, uint32 count) override;
		virtual void setScissorRects(const RhiRect* rects, uint32 count) override;
		virtual void setPrimitiveTopology(EPrimitiveTopologyType topology) override;

	public:
		virtual void setPipeline(const IRhiPipelineObject* pipeline) override;
		virtual void setPushConstants(uint32 rootParameterIndex, const void* data, uint32 sizeInBytes) override;
		virtual void setPipelineResourceBuffer(
			uint32 slot
			, IRhiBuffer* buffer
			, EResourceStateFlag targetResourceState = EResourceStateFlag::Common
			, EResourceStateFlag recoverResourceState = EResourceStateFlag::Common
			, uint64 offsetInBytes = 0
		) override;

	public:
		virtual void setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count) override;
		virtual void setIndexBuffer(const RhiIndexBufferView* view) override;
		virtual void copyBuffer(IRhiBuffer* destination, uint64 destinationOffset, IRhiBuffer* source, uint64 sourceOffset, uint64 sizeInBytes) override;
		virtual void copyBufferToTexture(IRhiTexture* destination, uint32 subresource, IRhiBuffer* source, const RhiTextureFootprint& footprint) override;

	public:
		virtual void transitionResources(const RhiResourceTransition* transitions, uint32 count) override;
		virtual void unorderedAccessBarrier(IRhiBuffer* const* buffers, uint32 count) override;

	public:
		virtual void setRenderTargets(const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle, uint32 rtvCount) override;
		virtual void clearRenderTargetView(RhiCpuDescriptorHandle rtvHandle, const float colorRgba[4]) override;
		virtual void clearDepthStencilView(RhiCpuDescriptorHandle dsvHandle, float depth, uint8_t stencil) override;

	public:
		virtual void drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation) override;
		virtual void drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation) override;

	public:
		virtual void dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ) override;
		virtual void dispatchIndirect(IRhiBuffer* arguments, uint64 offsetInBytes = 0) override;
		virtual void drawIndexedIndirect(IRhiBuffer* arguments, uint64 offsetInBytes = 0,
			uint32 drawCount = 1, uint32 argumentStrideInBytes = sizeof(RhiIndirectDrawIndexedArguments)) override;

	public:
		inline ID3D12GraphicsCommandList* getNativeCommandList() const { return _commandList.Get(); }
		bool isValid() const { return _allocator != nullptr && _commandList != nullptr; }

	private:
		D3D12Device*				_device = nullptr;
		D3D12GlobalResourceHeap*	_cbvSrvUavHeap = nullptr;
		D3D12GlobalResourceHeap*	_samplerHeap = nullptr;

	private:
		Microsoft::WRL::ComPtr<ID3D12CommandAllocator>		_allocator;
		Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList>	_commandList;
	};
}
