#pragma once
#include "D3D12BindlessHandle.h"

namespace keyh
{
	class D3D12GlobalResourceHeap;
	class D3D12Buffer;

	class D3D12BufferBindlessHandle : public D3D12BindlessHandle
	{
	public:
		D3D12BufferBindlessHandle(
			ID3D12Device* device
			, D3D12GlobalResourceHeap* descriptorHeap
			, D3D12Buffer* buffer
		);
		virtual ~D3D12BufferBindlessHandle() override = default;
	};
}
