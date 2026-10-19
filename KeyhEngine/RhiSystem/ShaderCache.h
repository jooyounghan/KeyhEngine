#pragma once
#include "RhiShaderReflectLayout.h"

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
			RhiShaderReflectLayout _shaderReflectLayout;

	public:
		const DynamicDataBuffer<byte>& getShaderBlob() const { return _shaderBlob; }
		const DynamicDataBuffer<byte>& getRootSignatureBlob() const { return _rootSignatureBlob; }
		const RhiShaderReflectLayout& getShaderReflectLayout() const { return _shaderReflectLayout; }
	};

	class REFLECTIVE(ShaderCache)
	{
#if defined KEYH_SHADER_COMPILER_ENABLED
		friend class ShaderCompiler;
#endif

		KEYH_REFLECT_DECLARE_BODY(ShaderCache)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
			HashMap<EShaderStage, ShaderBlob> _shaderBlobs;

	public:
		inline const HashMap<EShaderStage, ShaderBlob>& getShaderBlobs() const { return _shaderBlobs; }
		static bool loadFromBinary(const StaticStringA& binaryFilePath, ShaderCache& shaderCache);

	public:
		const ShaderBlob* findShaderBlob(EShaderStage shaderStage) const;
	};
}


#include "generated/ShaderCache.reflect_generated.inl"


