#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiCommandList;
	class IRhiFence;

	class IRhiCommandPool
	{
	public:
		IRhiCommandPool(ECommandQueueType queueType, uint32 commandListCount);
		virtual ~IRhiCommandPool() = default;

	public:
		IRhiCommandList* requestCommandList();
		// The completion fence must remain alive until update() makes this list available again.
		void returnCommandList(IRhiCommandList* commandList, IRhiFence* completionFence, uint64 completionValue);
		void update();

	public:
		inline ECommandQueueType getQueueType() const { return _queueType; }

	protected:
		enum class ECommandListState : uint8
		{
			Available,
			Requested,
			Pending
		};

		ECommandQueueType	_queueType;
		Vector<Ptr<IRhiCommandList>> _commandLists;
		Vector<ECommandListState> _commandListStates;
		Vector<IRhiFence*> _completionFences;
		Vector<uint64> _completionValues;
	};
}
