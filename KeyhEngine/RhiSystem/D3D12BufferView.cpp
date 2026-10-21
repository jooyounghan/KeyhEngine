#include "RhiSystemPch.h"
#include "D3D12BufferView.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12BufferView::D3D12BufferView(
		Ptr<D3D12GlobalResourceHeap> descriptorHeap,
		Microsoft::WRL::ComPtr<ID3D12Resource> resource,
		uint32 descriptorIndex)
		: _descriptorHeap(keyh::move(descriptorHeap))
		, _resource(keyh::move(resource))
		, _descriptorIndex(descriptorIndex)
	{}

	D3D12BufferView::~D3D12BufferView()
	{
		if (_descriptorHeap != nullptr && _descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}
}
