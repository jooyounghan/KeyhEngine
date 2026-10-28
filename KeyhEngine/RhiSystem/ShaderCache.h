#pragma once
#include "RhiShaderReflection.h"

namespace keyh
{
	class REFLECTIVE(ShaderBlob)
	{
#if defined KEYH_SHADER_COMPILER_ENABLED
		friend class ShaderCompiler;
#endif

		KEYH_REFLECT_DECLARE_BODY(ShaderBlob)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
		DynamicDataBuffer<byte> _shaderBlob;

		KEYH_REFLECT_PROPERTY()
		DynamicDataBuffer<byte> _rootSignatureBlob;

		KEYH_REFLECT_PROPERTY()
		RhiShaderReflection _shaderReflection;

	public:
		const DynamicDataBuffer<byte>& getShaderBlob() const { return _shaderBlob; }
		const DynamicDataBuffer<byte>& getRootSignatureBlob() const { return _rootSignatureBlob; }
		const RhiShaderReflection& getShaderReflection() const { return _shaderReflection; }
	};

	class REFLECTIVE(ShaderCache)
	{
#if defined KEYH_SHADER_COMPILER_ENABLED
		friend class ShaderRegistryManager;
#endif

		KEYH_REFLECT_DECLARE_BODY(ShaderCache)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
		HashMap<EShaderStage, ShaderBlob> _shaderBlobs;

	public:
		const ShaderBlob* getShaderBlob(EShaderStage shaderStage) const;
	};
}


#include "generated/ShaderCache.reflect_generated.inl"


