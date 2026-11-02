#include "RhiSystemPch.h"
#include "IRhiPipelineObject.h"

#include "ShaderCache.h"

namespace keyh
{
	IRhiPipelineObject::IRhiPipelineObject(
		ERhiPipelineType type
		, const ShaderCache& shaderCache
	)
		: _type(type)
	{
		for (uint8 shaderStageIdx = 0; shaderStageIdx < static_cast<uint8>(EShaderStage::Count); ++shaderStageIdx)
		{
			EShaderStage shaderStage = static_cast<EShaderStage>(shaderStageIdx);

			const ShaderBlob* shaderBlob = shaderCache.getShaderBlob(shaderStage);
			if (shaderBlob != nullptr)
			{
				_shaderReflections.push_back(&shaderBlob->getShaderReflection());
			}
		}
	}
}
