#pragma once

namespace keyh
{
	class IRhiPipelineLayout;

	class REFLECTIVE(IRhiPipelineObject)
	{
		KEYH_REFLECT_DECLARE_BODY(IRhiPipelineObject)

	public:
		virtual ~IRhiPipelineObject() = default;
		virtual IRhiPipelineLayout* getPipelineLayout() const = 0;
	};
}

#include "generated/IRhiPipelineObject.reflect_generated.inl"
