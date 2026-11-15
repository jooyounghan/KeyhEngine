#pragma once
#include "IRhiSampler.h"

namespace keyh
{
	class D3D12GlobalResourceHeap;

	class D3D12Sampler : public IRhiSampler
	{
	public:
		D3D12Sampler(
			ID3D12Device* device
			, D3D12GlobalResourceHeap* samplerHeap
			, const RhiStaticSamplerDesc& desc
		);
		virtual ~D3D12Sampler() override = default;

	public:
		inline D3D12_CPU_DESCRIPTOR_HANDLE getCpuHandle() const { return _cpuHandle; }
		inline D3D12_GPU_DESCRIPTOR_HANDLE getGpuHandle() const { return _gpuHandle; }
		inline bool isValid() const { return _descriptorHeapAllocIndex != kInvalidUint32 && _cpuHandle.ptr != 0 && _gpuHandle.ptr != 0; }


	private:
		D3D12_CPU_DESCRIPTOR_HANDLE _cpuHandle = {};
		D3D12_GPU_DESCRIPTOR_HANDLE _gpuHandle = {};
		uint32						_descriptorHeapAllocIndex = kInvalidUint32;
	};
}
