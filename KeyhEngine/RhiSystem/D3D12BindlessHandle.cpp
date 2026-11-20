#include "RhiSystemPch.h"
#include "D3D12BindlessHandle.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12BindlessHandle::D3D12BindlessHandle(D3D12GlobalResourceHeap* descriptorHeap)
		: _descriptorHeap(descriptorHeap)
	{}

	D3D12BindlessHandle::~D3D12BindlessHandle()
	{
		if (_descriptorHeap != nullptr && _descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}

	void D3D12BindlessHandle::allocateDescriptorIndex(
		D3D12_CPU_DESCRIPTOR_HANDLE& cpuHandle
		, D3D12_GPU_DESCRIPTOR_HANDLE& gpuHandle
	)
	{
		if (_descriptorHeap == nullptr)
		{
			KEYH_ASSERT(false, "Descriptor heap is not initialized.");
			return;
		}

		if (_descriptorHeap->allocate(cpuHandle, gpuHandle, _descriptorIndex) == false)
		{
			KEYH_ASSERT(false, "Failed to allocate a descriptor from the resource heap.");
			_descriptorHeap->free(_descriptorIndex);
		}
	}
}
