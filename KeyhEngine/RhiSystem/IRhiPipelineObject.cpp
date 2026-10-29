#include "RhiSystemPch.h"
#include "IRhiPipelineObject.h"
#include "PipelineTemplateManager.h"
#include "ShaderCache.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(IRhiPipelineObject)

	IRhiPipelineObject::IRhiPipelineObject(const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache)
		: IRhiPipelineObject()
	{
		KEYH_ASSERT_DEV(pipelineTemplate != nullptr, "A pipeline template is required to initialize the shader reflection layout.");
		KEYH_ASSERT_DEV(shaderCache != nullptr, "A shader cache is required to initialize the shader reflection layout.");
		if (pipelineTemplate == nullptr || shaderCache == nullptr)
			return;

		const Vector<ShaderEntry>& shaderEntries = pipelineTemplate->getShaderEntryList();
		for (const ShaderEntry& shaderEntry : shaderEntries)
		{
			const ShaderBlob* shaderBlob = shaderCache->findShaderBlob(shaderEntry.getStage());
			if (shaderBlob == nullptr)
			{
				KEYH_ASSERT(false, "Pipeline shader cache must contain valid reflected shader layout data for every declared stage.");
				return;
			}
			for (const RhiShaderResourceBinding& binding : shaderBlob->getShaderReflection().getBindings())
				_shaderReflection.addBinding(binding);
		}
	}
}

#include "generated/IRhiPipelineObject.reflect_generated.cpp.inl"
