#include "RhiSystemPch.h"
#include "IRhiSwapChain.h"

namespace keyh
{
	IRhiSwapChain::IRhiSwapChain(const RHISwapChainDesc& desc)
		: _desc(desc)
	{}
}
