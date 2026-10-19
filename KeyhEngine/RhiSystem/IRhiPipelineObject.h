#pragma once
#include "RhiEnum.h"
#include "RhiShaderReflectLayout.h"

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
		const RhiShaderReflectLayout& getShaderReflectLayout() const { return _shaderReflectLayout; }

	protected:
		RhiShaderReflectLayout _shaderReflectLayout;
	};
}

#include "generated/IRhiPipelineObject.reflect_generated.inl"
