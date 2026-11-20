#pragma once
#include "IRhiBindlessHandle.h"

struct ID3D12Resource;

namespace keyh
{
	class D3D12GlobalResourceHeap;
	class D3D12Texture;

	class D3D12TextureBindlessHandle : public IRhiBindlessHandle
	{
	public:
		D3D12TextureBindlessHandle(
			ID3D12Device* device
			, D3D12GlobalResourceHeap* descriptorHeap
			, D3D12Texture* texture
			, bool isCubeMap = false
		);
		~D3D12TextureBindlessHandle() override;

	private:
		D3D12GlobalResourceHeap*				_descriptorHeap = nullptr;
	};
}
