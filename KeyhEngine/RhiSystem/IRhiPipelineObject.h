#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class ShaderCache;
	class RhiShaderReflection;
	class RhiPipelineResourceLayout;

	class IRhiPipelineObject
	{
	public:
		IRhiPipelineObject(
			ERhiPipelineType type
			, const ShaderCache& shaderCache
			, const RhiPipelineResourceLayout* pipelineResourceLayout
		);
		virtual ~IRhiPipelineObject() = default;

	public:
		inline ERhiPipelineType getType() const { return _type; }
		inline const RhiPipelineResourceLayout* getPipelineResourceLayout() const { return _pipelineResourceLayout; }

	protected:
		ERhiPipelineType					_type = ERhiPipelineType::Unknown;
		Vector<const RhiShaderReflection*>	_shaderReflections;
		const RhiPipelineResourceLayout* _pipelineResourceLayout = nullptr;
	};
}
