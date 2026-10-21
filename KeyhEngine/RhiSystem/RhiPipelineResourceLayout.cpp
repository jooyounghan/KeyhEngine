#include "RhiSystemPch.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	void RhiPipelineResourceLayout::addBinding(const RhiPipelineResourceBinding& binding)
	{
		_bindings.push_back(binding);
	}

	void RhiPipelineResourceLayout::addPushConstantRange(const RhiPushConstantRange& range)
	{
		_pushConstantRanges.push_back(range);
	}
}
