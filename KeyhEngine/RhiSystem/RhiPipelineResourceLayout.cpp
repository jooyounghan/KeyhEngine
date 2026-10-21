#include "RhiSystemPch.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	void RhiPipelineResourceLayout::addBinding(const RhiPipelineResourceBinding& binding)
	{
		_bindings.push_back(binding);
	}
}
