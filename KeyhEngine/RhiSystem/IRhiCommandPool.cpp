#include "RhiSystemPch.h"
#include "IRhiCommandPool.h"
#include "IRhiCommandList.h"
#include "IRhiFence.h"

namespace keyh
{
	IRhiCommandPool::IRhiCommandPool(ECommandQueueType queueType, uint32 commandListCount)
		: _queueType(queueType)
	{
		KEYH_ASSERT(commandListCount > 0, "Command pool must preallocate at least one command list.");
		_commandLists.resize(commandListCount);
		_commandListStates.resize(commandListCount);
		_completionFences.resize(commandListCount);
		_completionValues.resize(commandListCount);
		for (uint32 commandListIndex = 0; commandListIndex < commandListCount; ++commandListIndex)
			_commandListStates[commandListIndex] = ECommandListState::Available;
	}

	IRhiCommandList* IRhiCommandPool::requestCommandList()
	{
		for (uint32 commandListIndex = 0; commandListIndex < _commandLists.size(); ++commandListIndex)
		{
			if (_commandListStates[commandListIndex] != ECommandListState::Available)
				continue;

			IRhiCommandList* commandList = _commandLists[commandListIndex].get();
			if (commandList == nullptr)
			{
				KEYH_ASSERT(false, "Command pool contains an uninitialized command list.");
				return nullptr;
			}

			_commandListStates[commandListIndex] = ECommandListState::Requested;
			return commandList;
		}

		return nullptr;
	}

	void IRhiCommandPool::returnCommandList(IRhiCommandList* commandList, IRhiFence* completionFence, uint64 completionValue)
	{
		if (commandList == nullptr || completionFence == nullptr)
		{
			KEYH_ASSERT(false, "A valid command list and completion fence are required when returning a submitted command list.");
			return;
		}

		for (uint32 commandListIndex = 0; commandListIndex < _commandLists.size(); ++commandListIndex)
		{
			if (_commandLists[commandListIndex].get() != commandList)
				continue;

			if (_commandListStates[commandListIndex] != ECommandListState::Requested)
			{
				KEYH_ASSERT(false, "Only a currently requested command list can be returned to its pool.");
				return;
			}

			if (completionFence->getCompletedValue() >= completionValue)
			{
				_commandListStates[commandListIndex] = ECommandListState::Available;
				return;
			}

			_commandListStates[commandListIndex] = ECommandListState::Pending;
			_completionFences[commandListIndex] = completionFence;
			_completionValues[commandListIndex] = completionValue;
			return;
		}

		KEYH_ASSERT(false, "Command list must belong to the pool it is returned to.");
	}

	void IRhiCommandPool::update()
	{
		for (uint32 commandListIndex = 0; commandListIndex < _commandLists.size(); ++commandListIndex)
		{
			if (_commandListStates[commandListIndex] != ECommandListState::Pending)
				continue;

			IRhiFence* completionFence = _completionFences[commandListIndex];
			if (completionFence == nullptr)
			{
				KEYH_ASSERT(false, "Pending command list must retain a valid completion fence until GPU completion.");
				continue;
			}

			if (completionFence->getCompletedValue() < _completionValues[commandListIndex])
				continue;

			_commandListStates[commandListIndex] = ECommandListState::Available;
			_completionFences[commandListIndex] = nullptr;
			_completionValues[commandListIndex] = 0;
		}
	}
}
