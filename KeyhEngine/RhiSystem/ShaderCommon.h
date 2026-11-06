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

	class REFLECTIVE(ShaderEntryPoint)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderEntryPoint)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Stage")
		EShaderStage _shaderStage;

		KEYH_REFLECT_PROPERTY(PropertyName = "EntryPoint")
		FlyweightStringA _entryPointName;

		KEYH_REFLECT_PROPERTY(PropertyName = "CompileVersion")
		FlyweightStringA _shaderCompileVersion;
	};
}
#include "generated/ShaderCommon.reflect_generated.inl"
