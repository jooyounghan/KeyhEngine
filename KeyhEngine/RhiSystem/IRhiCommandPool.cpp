#include "RhiSystemPch.h"
#include "IRhiCommandPool.h"

namespace keyh
{
	IRhiCommandPool::IRhiCommandPool(IRhiDevice* device, ECommandQueueType queueType)
		: _device(device)
		, _queueType(queueType)
	{}
}
