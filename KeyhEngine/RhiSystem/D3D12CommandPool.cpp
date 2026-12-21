#include "RhiSystemPch.h"
#include "D3D12CommandPool.h"
#include "D3D12Device.h"
#include "D3D12CommandList.h"

namespace keyh
{
	D3D12CommandPool::D3D12CommandPool(
		D3D12Device* device
		, D3D12GlobalResourceHeap* cbvSrvUavHeap
		, D3D12GlobalResourceHeap* samplerHeap
		, ECommandQueueType queueType
		, uint32 commandListCount
	)
		: IRhiCommandPool(queueType, commandListCount)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr || commandListCount == 0)
		{
			KEYH_ASSERT(false, "D3D12 device must be initialized and command list count must be nonzero before creating a command pool.");
			return;
		}

		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
			_commandLists[commandListIndex] = makePtr<IRhiCommandList, D3D12CommandList>(
				device, cbvSrvUavHeap, samplerHeap, _queueType
			);
	}

	bool D3D12CommandPool::isValid() const
	{
		for (const Ptr<IRhiCommandList>& commandList : _commandLists)
		{
			const D3D12CommandList* d3d12CommandList = static_cast<const D3D12CommandList*>(commandList.get());
			if (d3d12CommandList == nullptr || d3d12CommandList->isValid() == false)
				return false;
		}
		return _commandLists.empty() == false;
	}
}
