#include "RhiSystemPch.h"
#include "IRhiComputePipelineObject.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiComputePipelineDesc)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(IRhiComputePipelineObject, IRhiPipelineObject)

	IRhiComputePipelineObject::IRhiComputePipelineObject(const RhiComputePipelineDesc& desc)
		: _desc(desc)
	{}
}

#include "generated/IRhiComputePipelineObject.reflect_generated.cpp.inl"
