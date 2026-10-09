#include "RhiSystemPch.h"
#include "D3D12CommandQueue.h"
#include "D3D12Device.h"
#include "D3D12CommandList.h"
#include "D3D12Fence.h"

namespace keyh
{
	D3D12CommandQueue::D3D12CommandQueue(D3D12Device* device, ECommandQueueType commandQueueType)
	{
		ID3D12Device* d3d12Device = device->getNativeDevice();

		D3D12CommandQueueInfo commandQueueInfo = D3D12CommandQueueInfo::getInfo(commandQueueType);
		D3D12_COMMAND_QUEUE_DESC queueDesc = {};
		queueDesc.Type = commandQueueInfo._type;
		queueDesc.NodeMask = 0;
		queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
		queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

		d3d12Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&_commandQueue));
	}

	void D3D12CommandQueue::executeCommandLists(const IRhiCommandList* const* commandLists, uint32 commandListCount, IRhiFence* signalFence, uint64 signalValue)
	{
		if (_commandQueue == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 command queue must be valid before submitting command lists.");
			return;
		}

		D3D12Fence* d3d12Fence = dynamic_cast<D3D12Fence*>(signalFence);
		if (d3d12Fence == nullptr || d3d12Fence->getNativeFence() == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 command queue submission requires a valid D3D12 fence for completion tracking.");
			return;
		}

		if (commandListCount > 0 && commandLists == nullptr)
		{
			KEYH_ASSERT(false, "Command list array must be valid when submitting one or more command lists.");
			return;
		}

		Vector<ID3D12CommandList*> nativeCommandLists;
		nativeCommandLists.resize(commandListCount);
		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
		{
			if (commandLists[commandListIndex] == nullptr)
			{
				KEYH_ASSERT(false, "Every submitted command list must be valid.");
				return;
			}

			const D3D12CommandList* d3d12CommandList = dynamic_cast<const D3D12CommandList*>(commandLists[commandListIndex]);
			if (d3d12CommandList == nullptr)
			{
				KEYH_ASSERT(false, "D3D12 command queue can only submit D3D12 command lists.");
				return;
			}

			nativeCommandLists[commandListIndex] = d3d12CommandList->getNativeCommandList();
		}

		if (commandListCount > 0)
			_commandQueue->ExecuteCommandLists(commandListCount, nativeCommandLists.data());

		const HRESULT signalResult = _commandQueue->Signal(d3d12Fence->getNativeFence(), signalValue);
		if (FAILED(signalResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to signal D3D12 fence after queue submission. HRESULT: 0x%X", signalResult);
			return;
		}

		d3d12Fence->setTargetValue(signalValue);
	}
}
