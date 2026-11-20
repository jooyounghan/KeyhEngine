#pragma once
#include "IRhiSampler.h"
#include "D3D12BindlessHandle.h"

namespace keyh
{
	class D3D12GlobalResourceHeap;

	class D3D12Sampler : public IRhiSampler, public D3D12BindlessHandle
	{
	public:
		D3D12Sampler(
			ID3D12Device* device
			, D3D12GlobalResourceHeap* samplerHeap
			, const RhiSamplerDesc& desc
		);
		virtual ~D3D12Sampler() override = default;

	public:
		virtual bool isValid() const override { return _descriptorIndex != kInvalidUint32; }
		virtual uint32 getSamplerIndex() const override { return _descriptorIndex; }
	};
}
