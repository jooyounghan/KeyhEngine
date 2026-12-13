#include "RhiSystemPch.h"
#include "IRhiCommandList.h"
#include "IRhiBuffer.h"
#include "RhiResourceTransition.h"

namespace keyh
{
	bool IRhiCommandList::trackResourceStateRecovery(IRhiBuffer* buffer, EResourceStateFlag state)
	{
		if (buffer == nullptr)
		{
			KEYH_ASSERT(false, "A valid buffer is required when tracking its recovery state.");
			return false;
		}

		for (uint32 index = 0; index < static_cast<uint32>(_resourceStateRecoveries.size()); ++index)
		{
			if (_resourceStateRecoveries[index]._buffer != buffer)
				continue;
			if (_resourceStateRecoveries[index]._state != state)
			{
				KEYH_ASSERT(false, "A buffer must use the same recovery state for every binding in one command list.");
				return false;
			}
			return true;
		}

		_resourceStateRecoveries.push_back({ buffer, state });
		return true;
	}

	void IRhiCommandList::recoverResourceStates()
	{
		Vector<RhiResourceTransition> transitions;
		transitions.reserve(_resourceStateRecoveries.size());
		for (uint32 index = 0; index < static_cast<uint32>(_resourceStateRecoveries.size()); ++index)
		{
			ResourceStateRecovery& recovery = _resourceStateRecoveries[index];
			if (recovery._buffer == nullptr || recovery._buffer->getResourceState() == recovery._state)
				continue;
			transitions.push_back(RhiResourceTransition::transitionBuffer(
				recovery._buffer, recovery._buffer->getResourceState(), recovery._state));
			recovery._buffer->setResourceState(recovery._state);
		}
		_resourceStateRecoveries.clear();
		transitionResources(transitions.data(), static_cast<uint32>(transitions.size()));
	}
}

