#include "RhiSystemPch.h"
#include "D3D12CommandList.h"
#include "D3D12GlobalResourceHeap.h"
#include "D3D12Sampler.h"
#include "D3D12PipelineObject.h"
#include "D3D12RhiEnum.h"
#include "D3D12RhiConvert.h"
#include "D3D12Buffer.h"
#include "D3D12Texture.h"

namespace keyh
{
	D3D12CommandList::D3D12CommandList(
		ID3D12Device* device
		, D3D12GlobalResourceHeap* cbvSrvUavHeap
		, D3D12GlobalResourceHeap* samplerHeap
		, ECommandQueueType queueType
	)
		: IRhiCommandList(queueType)
		, _device(device)
		, _cbvSrvUavHeap(cbvSrvUavHeap)
		, _samplerHeap(samplerHeap)
	{
		D3D12CommandQueueInfo commandQueueInfo = D3D12CommandQueueInfo::getInfo(queueType);
		if (_device == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device is required before command list creation.");
			return;
		}

		HRESULT result = _device->CreateCommandAllocator(commandQueueInfo._type, IID_PPV_ARGS(&_allocator));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 command allocator. HRESULT: 0x%X", result);
			return;
		}

		result = _device->CreateCommandList(0, commandQueueInfo._type, _allocator.Get(), nullptr, IID_PPV_ARGS(_commandList.GetAddressOf()));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 command list. HRESULT: 0x%X", result);
			return;
		}

		const HRESULT closeResult = _commandList->Close();
		if (FAILED(closeResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to close newly created D3D12 command list. HRESULT: 0x%X", closeResult);
			_commandList.Reset();
		}
	}

	void D3D12CommandList::begin()
	{
		_boundPipeline = nullptr;
		if (_commandList == nullptr || _allocator == nullptr)
			return;

		const HRESULT allocatorResult = _allocator->Reset();
		if (FAILED(allocatorResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to reset D3D12 command allocator after GPU completion. HRESULT: 0x%X", allocatorResult);
			return;
		}

		const HRESULT result = _commandList->Reset(_allocator.Get(), nullptr);
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to begin D3D12 command list recording. HRESULT: 0x%X", result);
			return;
		}

		if (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)
		{
			if (_cbvSrvUavHeap == nullptr || _samplerHeap == nullptr
				|| _cbvSrvUavHeap->getNativeHeap() == nullptr || _samplerHeap->getNativeHeap() == nullptr)
			{
				KEYH_ASSERT(false, "Shader-visible D3D12 descriptor heaps must be initialized before command list recording.");
				return;
			}

			ID3D12DescriptorHeap* descriptorHeaps[] = {
				_cbvSrvUavHeap->getNativeHeap(),
				_samplerHeap->getNativeHeap()
			};
			_commandList->SetDescriptorHeaps(static_cast<UINT>(_countof(descriptorHeaps)), descriptorHeaps);
		}
	}

	void D3D12CommandList::end()
	{
		if (_commandList)
		{
			const HRESULT result = _commandList->Close();
			if (FAILED(result))
				KEYH_ASSERT_ARGS(false, "Failed to end D3D12 command list recording. HRESULT: 0x%X", result);
		}
	}

	void D3D12CommandList::reset()
	{
		begin();
	}

	void D3D12CommandList::setViewports(const RhiViewport* viewports, uint32 count)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Viewport commands require a Direct command list.");
			return;
		}
		if (_commandList == nullptr || count == 0 || viewports == nullptr)
		{
			KEYH_ASSERT_DEV(count == 0 || viewports != nullptr, "Viewport data must be valid when setting one or more viewports.");
			return;
		}
		if (count > D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)
		{
			KEYH_ASSERT(false, "Viewport count exceeds the D3D12 per-pipeline limit.");
			return;
		}

		Vector<D3D12_VIEWPORT> d3dViewports;
		d3dViewports.resize(count);
		for (uint32 viewportIndex = 0; viewportIndex < count; ++viewportIndex)
		{
			const RhiViewport& viewport = viewports[viewportIndex];
			d3dViewports[viewportIndex] = { viewport.x, viewport.y, viewport.width, viewport.height, viewport.minDepth, viewport.maxDepth };
		}
		_commandList->RSSetViewports(count, d3dViewports.data());
	}

	void D3D12CommandList::setScissorRects(const RhiRect* rects, uint32 count)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Scissor commands require a Direct command list.");
			return;
		}
		if (_commandList == nullptr || count == 0 || rects == nullptr)
		{
			KEYH_ASSERT_DEV(count == 0 || rects != nullptr, "Scissor rectangle data must be valid when setting one or more rectangles.");
			return;
		}
		if (count > D3D12_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE)
		{
			KEYH_ASSERT(false, "Scissor rectangle count exceeds the D3D12 per-pipeline limit.");
			return;
		}

		Vector<D3D12_RECT> d3dRects;
		d3dRects.resize(count);
		for (uint32 rectIndex = 0; rectIndex < count; ++rectIndex)
		{
			KEYH_ASSERT(rects[rectIndex].right >= rects[rectIndex].left && rects[rectIndex].bottom >= rects[rectIndex].top, "Scissor rectangles must have non-negative extents.");
			d3dRects[rectIndex] = { rects[rectIndex].left, rects[rectIndex].top, rects[rectIndex].right, rects[rectIndex].bottom };
		}
		_commandList->RSSetScissorRects(count, d3dRects.data());
	}

	void D3D12CommandList::setSampler(IRhiSampler* sampler, uint32 slot)
	{
		if (sampler == nullptr)
		{
			return;
		}

		if (_commandList == nullptr)
			return;
		
		//if (_boundPipeline == nullptr || _boundPipeline->getShaderReflection().containsBinding(EDescriptorType::Sampler, sampler->getDesc()._shaderRegister, sampler->getDesc()._registerSpace) == false)
		//{
		//	KEYH_ASSERT(false, "Sampler binding must match a sampler declared in the currently bound shader layout.");
		//	return;
		//}

		D3D12Sampler* d3d12Sampler = static_cast<D3D12Sampler*>(sampler);
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = d3d12Sampler->getGpuHandle();
		if (_queueType == ECommandQueueType::Direct)
			_commandList->SetGraphicsRootDescriptorTable(slot, gpuHandle);
		else if (_queueType == ECommandQueueType::Compute)
			_commandList->SetComputeRootDescriptorTable(slot, gpuHandle);
		else
			KEYH_ASSERT(false, "Sampler binding is not supported on a Copy command list.");
	}

	void D3D12CommandList::setRenderTargets(const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle, uint32 rtvCount)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Render target commands require a Direct command list.");
			return;
		}
		if (_commandList == nullptr || (rtvCount > 0 && rtvHandles == nullptr) || rtvCount > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
		{
			KEYH_ASSERT(false, "Render target handles and count must be valid for D3D12.");
			return;
		}
		Vector<D3D12_CPU_DESCRIPTOR_HANDLE> d3dRtvHandles;
		d3dRtvHandles.resize(rtvCount);
		for (uint32 rtvIndex = 0; rtvIndex < rtvCount; ++rtvIndex)
			d3dRtvHandles[rtvIndex].ptr = rtvHandles[rtvIndex].ptr;
		D3D12_CPU_DESCRIPTOR_HANDLE d3dDsvHandle = {};
		d3dDsvHandle.ptr = dsvHandle.ptr;
		_commandList->OMSetRenderTargets(rtvCount, rtvCount > 0 ? d3dRtvHandles.data() : nullptr, FALSE, dsvHandle.ptr != 0 ? &d3dDsvHandle : nullptr);
	}

	void D3D12CommandList::clearRenderTargetView(RhiCpuDescriptorHandle rtvHandle, const float colorRgba[4])
	{
		if (_queueType != ECommandQueueType::Direct || _commandList == nullptr || colorRgba == nullptr || rtvHandle.ptr == 0)
		{
			KEYH_ASSERT(false, "Clearing a render target requires a Direct command list and valid color and descriptor data.");
			return;
		}
		D3D12_CPU_DESCRIPTOR_HANDLE d3dHandle = {};
		d3dHandle.ptr = rtvHandle.ptr;
		_commandList->ClearRenderTargetView(d3dHandle, colorRgba, 0, nullptr);
	}

	void D3D12CommandList::clearDepthStencilView(RhiCpuDescriptorHandle dsvHandle, float depth, uint8_t stencil)
	{
		if (_queueType != ECommandQueueType::Direct || _commandList == nullptr || dsvHandle.ptr == 0)
		{
			KEYH_ASSERT(false, "Clearing depth stencil requires a Direct command list and a valid descriptor.");
			return;
		}
		D3D12_CPU_DESCRIPTOR_HANDLE d3dHandle = {};
		d3dHandle.ptr = dsvHandle.ptr;
		_commandList->ClearDepthStencilView(d3dHandle, D3D12_CLEAR_FLAG_DEPTH | D3D12_CLEAR_FLAG_STENCIL, depth, stencil, 0, nullptr);
	}

	void D3D12CommandList::drawInstanced(uint32 vertexCountPerInstance, uint32 instanceCount, uint32 startVertexLocation, uint32 startInstanceLocation)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Draw commands require a Direct command list.");
			return;
		}
		if (_commandList == nullptr || _boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Graphics)
		{
			KEYH_ASSERT(false, "Draw commands require a bound graphics pipeline and a valid command list.");
			return;
		}
		_commandList->DrawInstanced(vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation)
	{
		if (_queueType != ECommandQueueType::Direct)
		{
			KEYH_ASSERT(false, "Indexed draw commands require a Direct command list.");
			return;
		}
		if (_commandList == nullptr || _boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Graphics)
		{
			KEYH_ASSERT(false, "Indexed draw commands require a bound graphics pipeline and a valid command list.");
			return;
		}
		_commandList->DrawIndexedInstanced(indexCountPerInstance, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::setGraphicsRootSignature(ID3D12RootSignature* rootSignature)
	{
		_commandList->SetGraphicsRootSignature(rootSignature);
	}

	void D3D12CommandList::setComputeRootSignature(ID3D12RootSignature* rootSignature)
	{
		_commandList->SetComputeRootSignature(rootSignature);
	}

	void D3D12CommandList::dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ)
	{
		if (_queueType != ECommandQueueType::Direct && _queueType != ECommandQueueType::Compute)
		{
			KEYH_ASSERT(false, "Dispatch commands require a Direct or Compute command list.");
			return;
		}
		if (_commandList == nullptr || _boundPipeline == nullptr || _boundPipeline->getType() != ERhiPipelineType::Compute)
		{
			KEYH_ASSERT(false, "Dispatch commands require a bound compute pipeline and a valid command list.");
			return;
		}
		_commandList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}

	void D3D12CommandList::setPrimitiveTopology(EPrimitiveTopologyType topology)
	{
		if (_queueType != ECommandQueueType::Direct || _commandList == nullptr)
		{
			KEYH_ASSERT(false, "Primitive topology commands require a valid Direct command list.");
			return;
		}
		_commandList->IASetPrimitiveTopology(D3D12PrimitiveTopologyTypeInfo::getInfo(topology)._topology);
	}

	void D3D12CommandList::setPipeline(const IRhiPipelineObject* pipeline)
	{
		if (pipeline == nullptr)
		{
			KEYH_ASSERT(false, "A valid pipeline object is required for D3D12 pipeline binding.");
			return;
		}

		if (_commandList == nullptr)
			return;

		const D3D12PipelineObject* d3d12Pipeline = static_cast<const D3D12PipelineObject*>(pipeline);
		_commandList->SetPipelineState(d3d12Pipeline->getNativePipelineState());
		
		if (d3d12Pipeline->getType() == ERhiPipelineType::Graphics && _queueType == ECommandQueueType::Direct)
		{
			_boundPipeline = pipeline;
		}
		else if (d3d12Pipeline->getType() == ERhiPipelineType::Compute && (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute))
		{
			_boundPipeline = pipeline;
		}
		else
			KEYH_ASSERT(false, "Pipeline type is not supported by this command list queue.");
	}

	void D3D12CommandList::setPushConstants(uint32 rootParameterIndex, const void* data, uint32 sizeInBytes)
	{
		if (_commandList == nullptr || data == nullptr || sizeInBytes == 0 || sizeInBytes % sizeof(uint32) != 0)
		{
			KEYH_ASSERT(false, "Push constant data must be non-empty and contain whole 32-bit values.");
			return;
		}
		if (_boundPipeline == nullptr)
		{
			KEYH_ASSERT(false, "A pipeline must be bound before setting push constants.");
			return;
		}
		if (_boundPipeline->getType() == ERhiPipelineType::Graphics && _queueType == ECommandQueueType::Direct)
			_commandList->SetGraphicsRoot32BitConstants(rootParameterIndex, sizeInBytes / sizeof(uint32), data, 0);
		else if (_boundPipeline->getType() == ERhiPipelineType::Compute
			&& (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute))
			_commandList->SetComputeRoot32BitConstants(rootParameterIndex, sizeInBytes / sizeof(uint32), data, 0);
		else
			KEYH_ASSERT(false, "Push constants are not supported for the bound pipeline and command queue combination.");
	}

	void D3D12CommandList::setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count)
	{
		if (count == 0)
		{
			return;
		}
		if (_queueType != ECommandQueueType::Direct || _commandList == nullptr || views == nullptr || startSlot >= D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT || count > D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - startSlot)
		{
			KEYH_ASSERT(false, "Vertex buffer range must be valid on a Direct command list.");
			return;
		}

		D3D12_VERTEX_BUFFER_VIEW d3dViews[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT];
		for (uint32 i = 0; i < count; ++i)
		{
			if (views[i]._buffer == nullptr || views[i]._sizeInBytes == 0 || views[i]._strideInBytes == 0)
			{
				KEYH_ASSERT(false, "Vertex buffer views require a buffer and nonzero size and stride.");
				return;
			}
			const D3D12Buffer* buffer = static_cast<const D3D12Buffer*>(views[i]._buffer);
			const uint64 bufferSize = buffer->getDesc()._width;
			if (views[i]._offsetInBytes > bufferSize || views[i]._sizeInBytes > bufferSize - views[i]._offsetInBytes)
			{
				KEYH_ASSERT(false, "Vertex buffer view range exceeds the referenced buffer size.");
				return;
			}
			d3dViews[i] = D3D12RhiConverter::toD3D12VertexBufferView(views[i]);
		}
		_commandList->IASetVertexBuffers(startSlot, count, d3dViews);
	}

	void D3D12CommandList::setIndexBuffer(const RhiIndexBufferView* view)
	{
		KEYH_ASSERT_DEV(view != nullptr, "An index buffer view is required to bind an index buffer.");
		if (view == nullptr)
			return;
		if (_queueType != ECommandQueueType::Direct || _commandList == nullptr || view->_buffer == nullptr || view->_sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Index buffer binding requires a Direct command list and a valid buffer view.");
			return;
		}

		const D3D12Buffer* buffer = static_cast<const D3D12Buffer*>(view->_buffer);
		const uint64 bufferSize = buffer->getDesc()._width;
		const uint32 indexSize = view->_format == EIndexFormat::UInt16 ? sizeof(uint16) : sizeof(uint32);
		if (view->_offsetInBytes > bufferSize || view->_sizeInBytes > bufferSize - view->_offsetInBytes || view->_offsetInBytes % indexSize != 0 || view->_sizeInBytes % indexSize != 0)
		{
			KEYH_ASSERT(false, "Index buffer view must fit the buffer and align to the selected index format.");
			return;
		}

		D3D12_INDEX_BUFFER_VIEW d3dView = {};
		ID3D12Resource* resource = buffer->getNativeResource();
		if (resource == nullptr)
		{
			KEYH_ASSERT(false, "Index buffer view requires a valid D3D12 buffer resource.");
			return;
		}
		d3dView.BufferLocation = resource->GetGPUVirtualAddress() + view->_offsetInBytes;
		d3dView.SizeInBytes = view->_sizeInBytes;
		d3dView.Format = view->_format == EIndexFormat::UInt16 ? DXGI_FORMAT_R16_UINT : DXGI_FORMAT_R32_UINT;
		_commandList->IASetIndexBuffer(&d3dView);
	}

	void D3D12CommandList::copyBuffer(IRhiBuffer* destination, uint64 destinationOffset, IRhiBuffer* source, uint64 sourceOffset, uint64 sizeInBytes)
	{
		if (_commandList == nullptr || destination == nullptr || source == nullptr || sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Buffer copies require a recording command list, valid buffers, and a nonzero size.");
			return;
		}
		if (_queueType != ECommandQueueType::Direct && _queueType != ECommandQueueType::Copy)
		{
			KEYH_ASSERT(false, "Buffer copies require a Direct or Copy command list.");
			return;
		}
		if (destinationOffset > destination->getDesc()._width
			|| sourceOffset > source->getDesc()._width
			|| sizeInBytes > destination->getDesc()._width - destinationOffset
			|| sizeInBytes > source->getDesc()._width - sourceOffset)
		{
			KEYH_ASSERT(false, "Buffer copy offsets and size must fit within both buffers.");
			return;
		}

		D3D12Buffer* destinationBuffer = static_cast<D3D12Buffer*>(destination);
		D3D12Buffer* sourceBuffer = static_cast<D3D12Buffer*>(source);
		ID3D12Resource* destinationResource = destinationBuffer->getNativeResource();
		ID3D12Resource* sourceResource = sourceBuffer->getNativeResource();
		if (destinationResource == nullptr || sourceResource == nullptr)
		{
			KEYH_ASSERT(false, "Buffer copies require valid D3D12 buffer resources.");
			return;
		}
		_commandList->CopyBufferRegion(destinationResource, destinationOffset, sourceResource, sourceOffset, sizeInBytes);
	}

	void D3D12CommandList::copyBufferToTexture(
		IRhiTexture* destination
		, uint32 subresource
		, IRhiBuffer* source
		, const RhiTextureFootprint& footprint
	)
	{
		if (_commandList == nullptr || destination == nullptr || source == nullptr
			|| source->isValid() == false || source->getDesc()._dimension != EResourceDimension::Buffer
			|| (_queueType != ECommandQueueType::Direct && _queueType != ECommandQueueType::Copy))
		{
			KEYH_ASSERT(false, "Texture copies require valid resources and a recording Direct or Copy command list.");
			return;
		}

		ID3D12Resource* destinationResource = static_cast<D3D12Texture*>(destination)->getNativeResource();
		if (destinationResource == nullptr)
			return;

		const Vector<RhiTextureFootprint>& footPrints = destination->getUploadFootprints();
		if (subresource >= footPrints.size())
			return;

		const RhiTextureFootprint& expected = footPrints[subresource];
		const uint32 rowCount = expected._rowCount;
		const uint64 rowSize = expected._rowSize;
		if (footprint._width != expected._width || footprint._height != expected._height
			|| footprint._depth != expected._depth || footprint._rowPitch != expected._rowPitch
			|| footprint._rowCount != rowCount || footprint._rowSize != rowSize
			|| footprint._offset % D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT != 0
			|| rowCount == 0 || footprint._depth == 0)
		{
			KEYH_ASSERT(false, "Texture copy footprints must match the destination layout and placement alignment.");
			return;
		}

		const uint64 slicePitch = static_cast<uint64>(footprint._rowPitch) * rowCount;
		const uint64 lastSliceSize = static_cast<uint64>(footprint._rowPitch) * (rowCount - 1) + rowSize;
		const uint64 bufferSize = source->getDesc()._width;

		if (footprint._offset > bufferSize || lastSliceSize > bufferSize - footprint._offset
			|| (footprint._depth > 1 && slicePitch > (bufferSize - footprint._offset - lastSliceSize) / (footprint._depth - 1)))
		{
			KEYH_ASSERT(false, "The texture copy footprint must fit within the source buffer.");
			return;
		}

		D3D12_TEXTURE_COPY_LOCATION target = {};
		target.pResource = destinationResource;
		target.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
		target.SubresourceIndex = subresource;
		D3D12_TEXTURE_COPY_LOCATION origin = {};
		origin.pResource = static_cast<D3D12Buffer*>(source)->getNativeResource();
		origin.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
		origin.PlacedFootprint = D3D12RhiConverter::toD3D12TextureFootprint(destination->getDesc()._format, footprint);
		_commandList->CopyTextureRegion(&target, 0, 0, 0, &origin, nullptr);
	}

	void D3D12CommandList::resourceBarrier(const RhiResourceBarrier* barriers, uint32 count)
	{
		if (count == 0)
		{
			return;
		}
		if (_commandList == nullptr || barriers == nullptr)
		{
			KEYH_ASSERT(false, "Barrier data and a valid command list are required when recording resource barriers.");
			return;
		}

		Vector<D3D12_RESOURCE_BARRIER> d3dBarriers;
		d3dBarriers.resize(count);
		for (uint32 barrierIndex = 0; barrierIndex < count; ++barrierIndex)
			d3dBarriers[barrierIndex] = D3D12RhiConverter::toD3D12ResourceBarrier(barriers[barrierIndex]);
		_commandList->ResourceBarrier(count, d3dBarriers.data());
	}
}



