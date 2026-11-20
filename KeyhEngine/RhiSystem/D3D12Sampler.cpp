#include "RhiSystemPch.h"
#include "D3D12Sampler.h"
#include "D3D12RhiConvert.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12Sampler::D3D12Sampler(
		ID3D12Device* device
		, D3D12GlobalResourceHeap* samplerHeap
		, const RhiSamplerDesc& desc
	)
		: IRhiSampler(desc)
		, _descriptorHeap(samplerHeap)
	{
		if (device == nullptr || samplerHeap == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device and sampler descriptor heap are required.");
			return;
		}

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle;
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle;
		if (samplerHeap->allocate(cpuHandle, gpuHandle, _descriptorIndex) == false)
		{
			KEYH_ASSERT(false, "Failed to allocate a descriptor from the resource heap.");
			samplerHeap->free(_descriptorIndex);
		}

		D3D12_SAMPLER_DESC d3d12SamplerDesc = D3D12RhiConverter::toD3D12SamplerDesc(desc);
		device->CreateSampler(&d3d12SamplerDesc, cpuHandle);
	}

	D3D12Sampler::~D3D12Sampler()
	{
		if (_descriptorHeap != nullptr && _descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}
}
