#pragma once
#include "IRhiCommandPool.h"

namespace keyh
{
	class D3D12Device;

	class D3D12CommandPool : public IRhiCommandPool
	{
	public:
		D3D12CommandPool(D3D12Device* device, ECommandQueueType queueType, uint32 commandListCount);
		virtual ~D3D12CommandPool() override = default;
		bool isValid() const;
	};
}
