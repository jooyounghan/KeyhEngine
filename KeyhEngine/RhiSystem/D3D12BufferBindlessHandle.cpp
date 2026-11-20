#include "RhiSystemPch.h"
#include "D3D12BufferBindlessHandle.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12BufferBindlessHandle::D3D12BufferBindlessHandle(
		ID3D12Device* device
		, D3D12GlobalResourceHeap* descriptorHeap
		, D3D12Buffer* buffer
	)
		: IRhiBindlessHandle()
		, _descriptorHeap(descriptorHeap)
	{
		if (device == nullptr || descriptorHeap == nullptr || buffer == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device, descriptor heap, and resource are required to create a buffer view.");
			return;
		}

		const RhiBufferDesc& desc = buffer->getDesc();

		const uint64 alignedSize = MemoryUtil::align(desc._width, D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT);
		if (alignedSize == 0 || alignedSize > UINT32_MAX)
		{
			KEYH_ASSERT(false, "Uniform buffer size must fit in a D3D12 constant buffer view.");
			return;
		}

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle;
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle;
		if (descriptorHeap->allocate(cpuHandle, gpuHandle, _descriptorIndex) == false)
		{
			KEYH_ASSERT(false, "Failed to allocate a descriptor from the resource heap.");
			descriptorHeap->free(_descriptorIndex);
		}

		ID3D12Resource* resource = buffer->getNativeResource();
		D3D12_CONSTANT_BUFFER_VIEW_DESC viewDesc = {};
		viewDesc.BufferLocation = resource->GetGPUVirtualAddress();
		viewDesc.SizeInBytes = static_cast<UINT>(alignedSize);
		device->CreateConstantBufferView(&viewDesc, cpuHandle);
	}

	D3D12BufferBindlessHandle::~D3D12BufferBindlessHandle()
	{
		if (_descriptorHeap != nullptr && _descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}
}
