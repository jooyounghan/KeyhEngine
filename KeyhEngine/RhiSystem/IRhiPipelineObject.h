#pragma once
#include "RhiEnum.h"
#include "RhiShaderReflection.h"

namespace keyh
{
	class PipelineTemplate;
	class ShaderCache;

	class REFLECTIVE(IRhiPipelineObject)
	{
		KEYH_REFLECT_DECLARE_BODY(IRhiPipelineObject)
	public:
		IRhiPipelineObject(const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache);
		virtual ~IRhiPipelineObject() = default;
		virtual ERhiPipelineType getType() const = 0;
		virtual bool isValid() const = 0;
		const RhiShaderReflection& getShaderReflection() const { return _shaderReflection; }

	protected:
		RhiShaderReflection _shaderReflection;
	};
}

#include "generated/IRhiPipelineObject.reflect_generated.inl"
