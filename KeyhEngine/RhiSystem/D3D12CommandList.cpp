#include "RhiSystemPch.h"
#include "D3D12CommandList.h"
#include "D3D12Device.h"
#include "D3D12GlobalResourceHeap.h"
#include "D3D12Sampler.h"
#include "D3D12PipelineObject.h"
#include "D3D12RhiEnum.h"
#include "D3D12RhiConvert.h"
#include "D3D12Buffer.h"
#include "D3D12Texture.h"
#include "RhiResourceTransition.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	D3D12CommandList::D3D12CommandList(
		D3D12Device* device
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
		if (_device == nullptr || _device->getNativeDevice() == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 command lists require an initialized device at construction.");
			return;
		}
		if (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)
		{
			KEYH_ASSERT(_cbvSrvUavHeap != nullptr, "Shader command lists require a resource descriptor heap at construction.");
			KEYH_ASSERT(_samplerHeap != nullptr, "Shader command lists require a sampler descriptor heap at construction.");
			KEYH_ASSERT(_cbvSrvUavHeap->isValid() && _samplerHeap->isValid(), "Initialize shader-visible descriptor heaps before creating a shader command list.");
		}

		HRESULT result = _device->getNativeDevice()->CreateCommandAllocator(commandQueueInfo._type, IID_PPV_ARGS(&_allocator));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 command allocator. HRESULT: 0x%X", result);
			return;
		}

		result = _device->getNativeDevice()->CreateCommandList(0, commandQueueInfo._type, _allocator.Get(), nullptr, IID_PPV_ARGS(_commandList.GetAddressOf()));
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
			ID3D12DescriptorHeap* descriptorHeaps[] = {
				_cbvSrvUavHeap->getNativeHeap(),
				_samplerHeap->getNativeHeap()
			};
			_commandList->SetDescriptorHeaps(static_cast<UINT>(_countof(descriptorHeaps)), descriptorHeaps);
		}
	}

	void D3D12CommandList::end()
	{
		recoverResourceStates();
		const HRESULT result = _commandList->Close();
		if (FAILED(result))
			KEYH_ASSERT_ARGS(false, "Failed to end D3D12 command list recording. HRESULT: 0x%X", result);
	}

	void D3D12CommandList::reset()
	{
		begin();
	}

	void D3D12CommandList::setViewports(const RhiViewport* viewports, uint32 count)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Viewport commands require a Direct command list.");
		if (count == 0 || viewports == nullptr)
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Scissor commands require a Direct command list.");
		if (count == 0 || rects == nullptr)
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

	void D3D12CommandList::setRenderTargets(const RhiCpuDescriptorHandle* rtvHandles, RhiCpuDescriptorHandle dsvHandle, uint32 rtvCount)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Render target commands require a Direct command list.");
		if ((rtvCount > 0 && rtvHandles == nullptr) || rtvCount > D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT)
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Render target clearing requires a Direct command list.");
		if (colorRgba == nullptr || rtvHandle.ptr == 0)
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Depth stencil clearing requires a Direct command list.");
		if (dsvHandle.ptr == 0)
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Draw commands require a Direct command list.");
		KEYH_ASSERT_DEV(_boundPipeline != nullptr && _boundPipeline->getType() == ERhiPipelineType::Graphics, "Draw commands require a bound graphics pipeline.");
		_commandList->DrawInstanced(vertexCountPerInstance, instanceCount, startVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::drawIndexedInstanced(uint32 indexCountPerInstance, uint32 instanceCount, uint32 startIndexLocation, int32_t baseVertexLocation, uint32 startInstanceLocation)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Indexed draw commands require a Direct command list.");
		KEYH_ASSERT_DEV(_boundPipeline != nullptr && _boundPipeline->getType() == ERhiPipelineType::Graphics, "Indexed draw commands require a bound graphics pipeline.");
		_commandList->DrawIndexedInstanced(indexCountPerInstance, instanceCount, startIndexLocation, baseVertexLocation, startInstanceLocation);
	}

	void D3D12CommandList::drawIndexedIndirect(IRhiBuffer* arguments, uint64 offsetInBytes,
		uint32 drawCount, uint32 argumentStrideInBytes)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Indirect indexed draws require a Direct command list.");
		KEYH_ASSERT_DEV(_boundPipeline != nullptr && _boundPipeline->getType() == ERhiPipelineType::Graphics, "Indirect indexed draws require a bound graphics pipeline.");

		if (drawCount == 0)
			return;

		if (arguments == nullptr || arguments->isValid() == false || arguments->getHeapType() == EHeapType::Readback)
		{
			KEYH_ASSERT(false, "Indirect indexed draws require a valid Default or Upload argument buffer.");
			return;
		}

		const RhiBufferDesc& desc = arguments->getDesc();
		const uint64 argumentSize = sizeof(RhiIndirectDrawIndexedArguments);
		const uint64 requiredSize = static_cast<uint64>(drawCount - 1) * argumentStrideInBytes + argumentSize;
		if (desc._dimension != EResourceDimension::Buffer || offsetInBytes % sizeof(uint32) != 0
			|| argumentStrideInBytes < argumentSize || argumentStrideInBytes % sizeof(uint32) != 0
			|| offsetInBytes > desc._width || requiredSize > desc._width - offsetInBytes)
		{
			KEYH_ASSERT(false, "Indirect indexed draw arguments require a 4-byte aligned offset and stride, and every complete record must fit within the buffer.");
			return;
		}

		ID3D12CommandSignature* signature = _device->getOrCreateDrawIndexedSignature(argumentStrideInBytes);
		if (signature == nullptr)
			return;

		ID3D12Resource* argumentResource = static_cast<D3D12Buffer*>(arguments)->getNativeResource();
		const bool requiresTransition = arguments->getHeapType() == EHeapType::Default;

		const EResourceStateFlag shaderReadStates = static_cast<EResourceStateFlag>(
			static_cast<uint32>(arguments->getResourceState())
			& static_cast<uint32>(EResourceStateFlag::NonPixelShaderResource | EResourceStateFlag::PixelShaderResource));

		const EResourceStateFlag drawState = shaderReadStates | EResourceStateFlag::IndirectArgument;

		if (requiresTransition && arguments->getResourceState() != drawState)
		{
			const RhiResourceTransition transition = RhiResourceTransition::transitionBuffer(arguments, arguments->getResourceState(), drawState);
			transitionResources(&transition, 1);
			arguments->setResourceState(drawState);
		}

		_commandList->ExecuteIndirect(signature, drawCount, argumentResource, offsetInBytes, nullptr, 0);

		if (requiresTransition)
		{
			const RhiResourceTransition transition = RhiResourceTransition::transitionBuffer(arguments, drawState, EResourceStateFlag::Common);
			transitionResources(&transition, 1);
			arguments->setResourceState(EResourceStateFlag::Common);
		}
	}

	void D3D12CommandList::dispatch(uint32 threadGroupCountX, uint32 threadGroupCountY, uint32 threadGroupCountZ)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute, "Dispatch commands require a Direct or Compute command list.");
		KEYH_ASSERT_DEV(_boundPipeline != nullptr && _boundPipeline->getType() == ERhiPipelineType::Compute, "Dispatch commands require a bound compute pipeline.");
		_commandList->Dispatch(threadGroupCountX, threadGroupCountY, threadGroupCountZ);
	}

	void D3D12CommandList::dispatchIndirect(IRhiBuffer* arguments, uint64 offsetInBytes)
	{
		KEYH_ASSERT_DEV((_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)
			&& _boundPipeline != nullptr && _boundPipeline->getType() == ERhiPipelineType::Compute, "Indirect dispatch requires a bound compute pipeline on a Direct or Compute command list.");
		if (arguments == nullptr || arguments->isValid() == false || arguments->getHeapType() == EHeapType::Readback)
		{
			KEYH_ASSERT(false, "Indirect dispatch requires a valid Default or Upload argument buffer.");
			return;
		}
		const RhiBufferDesc& desc = arguments->getDesc();
		const uint64 argumentSize = sizeof(RhiIndirectDispatchArguments);
		if (desc._dimension != EResourceDimension::Buffer || offsetInBytes % sizeof(uint32) != 0
			|| offsetInBytes > desc._width || argumentSize > desc._width - offsetInBytes)
		{
			KEYH_ASSERT(false, "Indirect dispatch arguments must be 4-byte aligned and contain all three group counts within the buffer.");
			return;
		}

		ID3D12Resource* argumentResource = static_cast<D3D12Buffer*>(arguments)->getNativeResource();

		const bool requiresTransition = arguments->getHeapType() == EHeapType::Default;
		const EResourceStateFlag shaderReadStates = static_cast<EResourceStateFlag>(
			static_cast<uint32>(arguments->getResourceState())
			& static_cast<uint32>(EResourceStateFlag::NonPixelShaderResource | EResourceStateFlag::PixelShaderResource)
		);
		const EResourceStateFlag dispatchState = shaderReadStates | EResourceStateFlag::IndirectArgument;
		if (requiresTransition && arguments->getResourceState() != dispatchState)
		{
			const RhiResourceTransition transition = RhiResourceTransition::transitionBuffer(
				arguments, arguments->getResourceState(), dispatchState);
			transitionResources(&transition, 1);
			arguments->setResourceState(dispatchState);
		}

		_commandList->ExecuteIndirect(_device->getDispatchSignature(), 1, argumentResource, offsetInBytes, nullptr, 0);

		if (requiresTransition)
		{
			const RhiResourceTransition transition = RhiResourceTransition::transitionBuffer(
				arguments, dispatchState, EResourceStateFlag::Common);
			transitionResources(&transition, 1);
			arguments->setResourceState(EResourceStateFlag::Common);
		}
	}

	void D3D12CommandList::setPrimitiveTopology(EPrimitiveTopologyType topology)
	{
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Primitive topology commands require a valid Direct command list.");
		_commandList->IASetPrimitiveTopology(D3D12PrimitiveTopologyTypeInfo::getInfo(topology)._topology);
	}

	void D3D12CommandList::setPipeline(const IRhiPipelineObject* pipeline)
	{
		if (pipeline == nullptr)
		{
			KEYH_ASSERT(false, "A valid pipeline object is required for D3D12 pipeline binding.");
			return;
		}

		const D3D12PipelineObject* d3d12Pipeline = static_cast<const D3D12PipelineObject*>(pipeline);

		ID3D12PipelineState* pipelineState = d3d12Pipeline->getNativePipelineState();
		ID3D12RootSignature* rootSignature = d3d12Pipeline->getNativeRootSignature();

		KEYH_ASSERT_DEV((d3d12Pipeline->getType() == ERhiPipelineType::Graphics && _queueType == ECommandQueueType::Direct)
			|| (d3d12Pipeline->getType() == ERhiPipelineType::Compute
				&& (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)),
			"Pipeline type is not supported by this command list queue.");
		if (d3d12Pipeline->getType() == ERhiPipelineType::Graphics)
			_commandList->SetGraphicsRootSignature(rootSignature);
		else
			_commandList->SetComputeRootSignature(rootSignature);

		_commandList->SetPipelineState(pipelineState);
		_boundPipeline = pipeline;
	}

	void D3D12CommandList::setPushConstants(uint32 rootParameterIndex, const void* data, uint32 sizeInBytes)
	{
		KEYH_ASSERT_DEV(_boundPipeline != nullptr, "Bind a pipeline with a resource layout before setting push constants.");
		const RhiPipelineResourceLayout* layout = _boundPipeline->getPipelineResourceLayout();
		const RhiPushConstantRange* range = layout->getPushConstantRange(rootParameterIndex);
		if (range == nullptr)
		{
			KEYH_ASSERT(false, "The bound pipeline must declare a push constant range at the requested slot.");
			return;
		}
		if (range->validate(data, sizeInBytes) == false)
		{
			KEYH_ASSERT(false, "Push constant data must be non-empty, 32-bit aligned in size, and fit the declared value count.");
			return;
		}

		KEYH_ASSERT_DEV((_boundPipeline->getType() == ERhiPipelineType::Graphics && _queueType == ECommandQueueType::Direct)
			|| (_boundPipeline->getType() == ERhiPipelineType::Compute
				&& (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)),
			"Push constants are not supported for the bound pipeline and command queue combination.");
		if (_boundPipeline->getType() == ERhiPipelineType::Graphics)
			_commandList->SetGraphicsRoot32BitConstants(rootParameterIndex, sizeInBytes / sizeof(uint32), data, 0);
		else
			_commandList->SetComputeRoot32BitConstants(rootParameterIndex, sizeInBytes / sizeof(uint32), data, 0);
	}

	void D3D12CommandList::setPipelineResourceBuffer(
		uint32 slot
		, IRhiBuffer* buffer
		, EResourceStateFlag targetResourceState
		, EResourceStateFlag recoverResourceState
		, uint64 offsetInBytes
	)
	{
		KEYH_ASSERT_DEV(_boundPipeline != nullptr, "Bind a pipeline with a resource layout before setting a pipeline resource buffer.");

		const RhiPipelineResourceLayout* layout = _boundPipeline->getPipelineResourceLayout();
		const RhiPipelineResourceBinding* binding = layout->getBinding(slot);
		if (binding == nullptr)
		{
			KEYH_ASSERT(false, "The bound pipeline must declare a buffer binding at the requested resource slot.");
			return;
		}
		if (binding->validate(buffer, offsetInBytes) == false)
		{
			KEYH_ASSERT(false, "A pipeline resource buffer must be valid and its offset must be within the buffer.");
			return;
		}

		const RhiBufferDesc& desc = buffer->getDesc();
		if (desc._format != EResourceFormat::Unknown)
		{
			KEYH_ASSERT(false, "D3D12 root buffer descriptors require an untyped buffer resource.");
			return;
		}

		const D3D12Buffer* d3d12Buffer = static_cast<const D3D12Buffer*>(buffer);
		ID3D12Resource* resource = d3d12Buffer->getNativeResource();

		const D3D12_GPU_VIRTUAL_ADDRESS baseAddress = resource->GetGPUVirtualAddress();
		if (baseAddress == 0 || offsetInBytes > kInvalidUint64 - baseAddress)
		{
			KEYH_ASSERT(false, "A pipeline resource buffer must have a valid GPU virtual address.");
			return;
		}
		const D3D12_GPU_VIRTUAL_ADDRESS address = baseAddress + offsetInBytes;

		if (binding->_descriptorType == EDescriptorType::UniformBuffer)
		{
			if (address % D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT != 0)
			{
				KEYH_ASSERT(false, "A root constant buffer address must be aligned to 256 bytes.");
				return;
			}
		}
		else if (binding->_descriptorType == EDescriptorType::StorageBufferReadOnly)
		{
			if (address % sizeof(uint32) != 0
				|| (static_cast<uint32>(desc._resourceFlags) & static_cast<uint32>(EResourceFlag::DenyShaderResource)) != 0)
			{
				KEYH_ASSERT(false, "A root shader resource buffer requires a 4-byte aligned address and shader resource access.");
				return;
			}
		}
		else if (binding->_descriptorType == EDescriptorType::StorageBufferReadWrite)
		{
			if (address % sizeof(uint32) != 0
				|| (static_cast<uint32>(desc._resourceFlags) & static_cast<uint32>(EResourceFlag::UnorderedAccess)) == 0)
			{
				KEYH_ASSERT(false, "A root unordered access buffer requires a 4-byte aligned address and unordered access support.");
				return;
			}
		}
		else
		{
			KEYH_ASSERT(false, "The requested resource slot must declare a root CBV, SRV, or UAV buffer.");
			return;
		}

		KEYH_ASSERT_DEV((_boundPipeline->getType() == ERhiPipelineType::Graphics && _queueType == ECommandQueueType::Direct)
			|| (_boundPipeline->getType() == ERhiPipelineType::Compute
				&& (_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Compute)), "A root buffer descriptor requires a compatible graphics or compute pipeline and command queue.");
		if (targetResourceState != recoverResourceState)
		{
			if (trackResourceStateRecovery(buffer, recoverResourceState) == false)
				return;
		}

		if (buffer->getResourceState() != targetResourceState)
		{
			const RhiResourceTransition transition = RhiResourceTransition::transitionBuffer(
				buffer, buffer->getResourceState(), targetResourceState
			);
			transitionResources(&transition, 1);
			buffer->setResourceState(targetResourceState);
		}

		if (_boundPipeline->getType() == ERhiPipelineType::Graphics)
		{
			if (binding->_descriptorType == EDescriptorType::UniformBuffer)
				_commandList->SetGraphicsRootConstantBufferView(slot, address);
			else if (binding->_descriptorType == EDescriptorType::StorageBufferReadOnly)
				_commandList->SetGraphicsRootShaderResourceView(slot, address);
			else
				_commandList->SetGraphicsRootUnorderedAccessView(slot, address);
		}
		else
		{
			if (binding->_descriptorType == EDescriptorType::UniformBuffer)
				_commandList->SetComputeRootConstantBufferView(slot, address);
			else if (binding->_descriptorType == EDescriptorType::StorageBufferReadOnly)
				_commandList->SetComputeRootShaderResourceView(slot, address);
			else
				_commandList->SetComputeRootUnorderedAccessView(slot, address);
		}
	}

	void D3D12CommandList::setVertexBuffers(const RhiVertexBufferView* views, uint32 startSlot, uint32 count)
	{
		if (count == 0)
		{
			return;
		}
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Vertex buffer binding requires a Direct command list.");
		if (views == nullptr || startSlot >= D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT || count > D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT - startSlot)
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct, "Index buffer binding requires a Direct command list.");
		if (view->_buffer == nullptr || view->_sizeInBytes == 0)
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
		if (destination == nullptr || source == nullptr || sizeInBytes == 0)
		{
			KEYH_ASSERT(false, "Buffer copies require a recording command list, valid buffers, and a nonzero size.");
			return;
		}
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Copy, "Buffer copies require a Direct or Copy command list.");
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
		KEYH_ASSERT_DEV(_queueType == ECommandQueueType::Direct || _queueType == ECommandQueueType::Copy,
			"Texture copies require a Direct or Copy command list.");
		if (destination == nullptr || source == nullptr
			|| source->isValid() == false || source->getDesc()._dimension != EResourceDimension::Buffer)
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

	void D3D12CommandList::transitionResources(const RhiResourceTransition* transitions, uint32 count)
	{
		if (count == 0)
		{
			return;
		}
		if (transitions == nullptr)
		{
			KEYH_ASSERT(false, "Resource transitions require valid transition data.");
			return;
		}

		Vector<D3D12_RESOURCE_BARRIER> d3dBarriers;
		d3dBarriers.resize(count);
		for (uint32 transitionIndex = 0; transitionIndex < count; ++transitionIndex)
			d3dBarriers[transitionIndex] = D3D12RhiConverter::toD3D12ResourceTransition(transitions[transitionIndex]);
		_commandList->ResourceBarrier(count, d3dBarriers.data());
	}

	void D3D12CommandList::unorderedAccessBarrier(IRhiBuffer* const* buffers, uint32 count)
	{
		if (count == 0)
			return;
		if (buffers == nullptr)
		{
			KEYH_ASSERT(false, "Unordered access barriers require valid buffers.");
			return;
		}

		Vector<D3D12_RESOURCE_BARRIER> d3dBarriers;
		d3dBarriers.resize(count);
		for (uint32 index = 0; index < count; ++index)
		{
			if (buffers[index] == nullptr || buffers[index]->isValid() == false)
			{
				KEYH_ASSERT(false, "Unordered access barriers require valid buffers.");
				return;
			}
			KEYH_ASSERT_DEV(buffers[index]->getResourceState() == EResourceStateFlag::UnorderedAccess,
				"Unordered access barriers require buffers in the UnorderedAccess state.");
			d3dBarriers[index] = D3D12RhiConverter::toD3D12UnorderedAccessBarrier(buffers[index]);
		}
		_commandList->ResourceBarrier(count, d3dBarriers.data());
	}
}



