#include "RhiSystemPch.h"
#include "IRhiMemoryHeap.h"

namespace keyh
{
	IRhiMemoryHeap::IRhiMemoryHeap(const RhiHeapDesc& desc)
		: _desc(desc)
	{}
}
