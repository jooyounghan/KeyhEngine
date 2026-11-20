#pragma once
#include "IRhiBindlessHandle.h"

namespace keyh
{
	class D3D12BindlessHandle : public IRhiBindlessHandle
	{
	public:
		D3D12BindlessHandle(D3D12GlobalResourceHeap* descriptorHeap);
		virtual ~D3D12BindlessHandle() override;

	protected:
		void allocateDescriptorIndex(D3D12_CPU_DESCRIPTOR_HANDLE& cpuHandle, D3D12_GPU_DESCRIPTOR_HANDLE& gpuHandle);

	protected:
		D3D12GlobalResourceHeap* _descriptorHeap;
	};

}


