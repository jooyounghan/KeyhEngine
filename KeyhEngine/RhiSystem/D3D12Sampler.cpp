#include "RhiSystemPch.h"
#include "D3D12Sampler.h"
#include "D3D12RhiConvert.h"
#include "D3D12Device.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12Sampler::D3D12Sampler(D3D12Device* device, const RhiStaticSamplerDesc& desc)
		: IRhiSampler(desc)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr || device->getSamplerHeap() == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device and sampler descriptor heap are required.");
			return;
		}
		if (device->getSamplerHeap()->allocate(_cpuHandle, _gpuHandle, _descriptorHeapAllocIndex) == false)
			return;

		D3D12_SAMPLER_DESC d3d12SamplerDesc = D3D12RhiConverter::toD3D12SamplerDesc(desc);
		device->getNativeDevice()->CreateSampler(&d3d12SamplerDesc, _cpuHandle);
	}
}
