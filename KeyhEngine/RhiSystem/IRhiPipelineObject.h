#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class REFLECTIVE(IRhiPipelineObject)
	{
		KEYH_REFLECT_DECLARE_BODY(IRhiPipelineObject)
	public:
		virtual ~IRhiPipelineObject() = default;
		virtual ERhiPipelineType getType() const = 0;
		virtual bool isValid() const = 0;
	};
}

#include "generated/IRhiPipelineObject.reflect_generated.inl"
