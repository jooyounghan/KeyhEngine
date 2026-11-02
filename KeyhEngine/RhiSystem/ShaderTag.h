#pragma once
#include "ResourceID.h"

namespace keyh
{
	struct ShaderTag
	{
	public:
		static ResourceID<ShaderTag>	getShaderID(const FlyweightStringA& shaderName);
		static ResourceID<ShaderTag>	getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName);
		static StaticStringA			getShaderCacheName(ResourceID<ShaderTag> shaderID);
	};
}
