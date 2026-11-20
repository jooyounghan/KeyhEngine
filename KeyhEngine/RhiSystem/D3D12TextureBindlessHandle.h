#pragma once
#include "D3D12BindlessHandle.h"

struct ID3D12Resource;

namespace keyh
{
	class D3D12GlobalResourceHeap;
	class D3D12Texture;

	class D3D12TextureBindlessHandle : public D3D12BindlessHandle
	{
	public:
		D3D12TextureBindlessHandle(
			ID3D12Device* device
			, D3D12GlobalResourceHeap* descriptorHeap
			, D3D12Texture* texture
			, bool isCubeMap = false
		);
		virtual ~D3D12TextureBindlessHandle() override = default;
	};
}
