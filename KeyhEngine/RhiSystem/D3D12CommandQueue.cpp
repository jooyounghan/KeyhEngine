#include "RhiSystemPch.h"
#include "D3D12CommandQueue.h"
#include "D3D12Device.h"
#include "D3D12CommandList.h"
#include "D3D12Fence.h"

namespace keyh
{
	D3D12CommandQueue::D3D12CommandQueue(D3D12Device* device, ECommandQueueType commandQueueType)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device is required to create a command queue.");
			return;
		}

		ID3D12Device* d3d12Device = device->getNativeDevice();

		D3D12CommandQueueInfo commandQueueInfo = D3D12CommandQueueInfo::getInfo(commandQueueType);
		D3D12_COMMAND_QUEUE_DESC queueDesc = {};
		queueDesc.Type = commandQueueInfo._type;
		queueDesc.NodeMask = 0;
		queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
		queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

		const HRESULT result = d3d12Device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&_commandQueue));
		if (FAILED(result))
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 command queue. HRESULT: 0x%X", result);
	}

	void D3D12CommandQueue::executeCommandLists(const IRhiCommandList* const* commandLists, uint32 commandListCount, IRhiFence* signalFence, uint64 signalValue)
	{
		if (_commandQueue == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 command queue must be valid before submitting command lists.");
			return;
		}

		if (signalFence == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 command queue submission requires a valid completion fence.");
			return;
		}
		D3D12Fence* d3d12Fence = static_cast<D3D12Fence*>(signalFence);
		if (d3d12Fence->getNativeFence() == nullptr)
		{
			KEYH_ASSERT(false, "D3D12 completion fence must contain a valid native fence.");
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

			const D3D12CommandList* d3d12CommandList = static_cast<const D3D12CommandList*>(commandLists[commandListIndex]);
			if (d3d12CommandList == nullptr || d3d12CommandList->getNativeCommandList() == nullptr)
			{
				KEYH_ASSERT(false, "Submitted command lists must contain a valid D3D12 command list.");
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
