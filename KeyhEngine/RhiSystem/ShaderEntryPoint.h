#pragma once

namespace keyh
{
	class REFLECTIVE(ShaderEntryPoint)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderEntryPoint)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "FileName")
		FlyweightStringA _shaderFileName;

		KEYH_REFLECT_PROPERTY(PropertyName = "Stage")
		EShaderStage _shaderStage;

		KEYH_REFLECT_PROPERTY(PropertyName = "EntryPoint")
		FlyweightStringA _entryPointName;

		KEYH_REFLECT_PROPERTY(PropertyName = "CompileVersion")
		FlyweightStringA _shaderCompileVersion;
	};
}
#include "generated/ShaderEntryPoint.reflect_generated.inl"
