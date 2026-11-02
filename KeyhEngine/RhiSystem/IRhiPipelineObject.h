#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class ShaderCache;
	class RhiShaderReflection;

	class IRhiPipelineObject
	{
	public:
		IRhiPipelineObject(
			ERhiPipelineType type
			, const ShaderCache& shaderCache
		);
		virtual ~IRhiPipelineObject() = default;

	public:
		inline ERhiPipelineType getType() const { return _type; }

	protected:
		ERhiPipelineType					_type = ERhiPipelineType::Unknown;
		Vector<const RhiShaderReflection*>	_shaderReflections;
	};
}