#pragma once

namespace keyh
{
	RESOURCE_TAG(ShaderTag)
	{
	public:
		static ResourceID<ShaderTag>	getShaderID(const FlyweightStringA& shaderName);
		static ResourceID<ShaderTag>	getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName);
		static StaticStringA			getShaderCacheName(ResourceID<ShaderTag> shaderID);
	};

	using ShaderID = ResourceID<ShaderTag>;
}
