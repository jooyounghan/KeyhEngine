#pragma once
#include "RhiShaderReflection.h"
namespace keyh
{
	class ShaderBlob;

	// Shader Compiler는 DXC Compiler + HLSL를 기반으로 하기에 
	// Window를 위한 클래스로 설계

	class ShaderCompiler
	{
	public:
		ShaderCompiler();
		~ShaderCompiler() = default;

#if defined KEYH_SHADER_COMPILER_ENABLED
	private:
		Microsoft::WRL::ComPtr<IDxcCompiler3>		_compiler;
		Microsoft::WRL::ComPtr<IDxcUtils>			_utils;

	private:
		static Microsoft::WRL::ComPtr<IDxcIncludeHandler> _defaultIncludeHandler;

	public:
		inline static IDxcIncludeHandler* getDefaultIncludeHandler() { return _defaultIncludeHandler.Get(); }

	public:
		bool compileShader(
			const StringViewA& shaderFilePath
			, const StringViewA& shaderIncludePath
			, const StringViewA& materialFilePath
			, const StringViewA & entryPointName
			, const StringViewA& shaderCompileVersion
			, bool useDebugOption
			, ShaderBlob& shaderBlobOut
		) const;
#endif
	};
}
