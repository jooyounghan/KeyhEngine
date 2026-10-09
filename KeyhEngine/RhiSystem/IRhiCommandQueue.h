#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiCommandList;
	class IRhiDevice;
	class IRhiFence;

	class IRhiCommandQueue
	{
	public:
		IRhiCommandQueue();
		virtual ~IRhiCommandQueue() = default;

	public:
		virtual void executeCommandLists(const IRhiCommandList* const* commandLists, uint32 commandListCount, IRhiFence* signalFence, uint64 signalValue) = 0;
	};
}
