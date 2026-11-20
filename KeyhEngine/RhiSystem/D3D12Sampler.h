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
			, const RhiSamplerDesc& desc
		);
		~D3D12Sampler() override;

	private:
		D3D12GlobalResourceHeap* _descriptorHeap = nullptr;
	};
}
