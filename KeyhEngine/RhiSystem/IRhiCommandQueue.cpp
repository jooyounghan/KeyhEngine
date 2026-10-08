#include "RhiSystemPch.h"
#include "IRhiCommandQueue.h"

namespace keyh
{
	IRhiCommandQueue::IRhiCommandQueue(ECommandQueueType commandQueueType)
		: _commandQueueType(commandQueueType)
	{}
}
