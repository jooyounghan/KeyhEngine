#include "RhiSystemPch.h"
#include "IRhiSampler.h"

namespace keyh
{
	IRhiSampler::IRhiSampler(const RhiSamplerDesc& desc)
		: IRhiBindlessHandle()
		, _desc(desc)
	{

	}
}