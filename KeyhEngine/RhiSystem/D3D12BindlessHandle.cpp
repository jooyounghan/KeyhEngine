#include "RhiSystemPch.h"
#include "D3D12BindlessHandle.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12BindlessHandle::D3D12BindlessHandle(D3D12GlobalResourceHeap* descriptorHeap)
		: _descriptorHeap(descriptorHeap)
	{
		KEYH_ASSERT(_descriptorHeap != nullptr, "D3D12 bindless handles require a descriptor heap at construction.");
		KEYH_ASSERT(_descriptorHeap->isValid(), "Initialize the descriptor heap before creating a D3D12 bindless handle.");
	}

	D3D12BindlessHandle::~D3D12BindlessHandle()
	{
		if (_descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}

	void D3D12BindlessHandle::allocateDescriptorIndex(
		D3D12_CPU_DESCRIPTOR_HANDLE& cpuHandle
		, D3D12_GPU_DESCRIPTOR_HANDLE& gpuHandle
	)
	{
		if (_descriptorHeap->allocate(cpuHandle, gpuHandle, _descriptorIndex) == false)
		{
			KEYH_ASSERT(false, "Failed to allocate a descriptor from the resource heap.");
			_descriptorHeap->free(_descriptorIndex);
		}
	}
}
