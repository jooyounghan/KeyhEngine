#include "RhiSystemPch.h"
#include "D3D12CommandPool.h"
#include "D3D12Device.h"
#include "D3D12CommandList.h"

namespace keyh
{
	D3D12CommandPool::D3D12CommandPool(D3D12Device* device, ECommandQueueType queueType, uint32 commandListCount)
		: IRhiCommandPool(queueType, commandListCount)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr || commandListCount == 0)
		{
			KEYH_ASSERT(false, "D3D12 device must be initialized and command list count must be nonzero before creating a command pool.");
			return;
		}

		ID3D12Device* nativeDevice = device->getNativeDevice();
		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
			_commandLists[commandListIndex] = makePtr<IRhiCommandList, D3D12CommandList>(nativeDevice, _queueType);
	}
}
