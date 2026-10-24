#pragma once

#include "IRhiBufferView.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	class D3D12BufferView : public IRhiBufferView
	{
	public:
		D3D12BufferView(
			D3D12GlobalResourceHeap* descriptorHeap
			, Microsoft::WRL::ComPtr<ID3D12Resource> resource
			, uint32 descriptorIndex
		);
		virtual ~D3D12BufferView() override;

	public:
		virtual uint32 getBindlessDescriptorIndex() const override { return _descriptorIndex; }

	private:
		D3D12GlobalResourceHeap*				_descriptorHeap;
		Microsoft::WRL::ComPtr<ID3D12Resource>	_resource;
		uint32									_descriptorIndex = kInvalidUint32;
	};
}
