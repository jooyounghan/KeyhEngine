#include "RhiShaderReflectLayout.h"

namespace keyh
{
	// Shader Compiler는 DXC Compiler + HLSL를 기반으로 하기에 
	// Window를 위한 클래스로 설계

#if defined(KEYH_SHADER_COMPILER_ENABLED)
	struct ShaderBinaryData
	{
		Microsoft::WRL::ComPtr<IDxcBlob> _shaderCacheBlob;
		Microsoft::WRL::ComPtr<IDxcBlob> _rootSignatureCacheBlob;
		RhiShaderReflectLayout _shaderReflectLayout;
	};

	class ShaderCompiler
	{
	public:
		ShaderCompiler() = default;
		~ShaderCompiler() = default;

	protected:
		Microsoft::WRL::ComPtr<IDxcCompiler3>   _compiler;
		Microsoft::WRL::ComPtr<IDxcUtils>       _utils;

	protected:
		static Microsoft::WRL::ComPtr<IDxcIncludeHandler> _defaultIncludeHandler;

	public:
		inline IDxcUtils*					getUtils() { return _utils.Get(); }
		inline static IDxcIncludeHandler*	getDefaultIncludeHandler() { return _defaultIncludeHandler.Get(); }

	public:
		void				initialize();

	public:
		ShaderBinaryData	compileShader(
			const StaticStringW& shaderFilePath
			, const StaticStringW& shaderIncludePath
			, EShaderStage shaderStage
			, const StaticStringW& entryPoint
			, const StaticStringW& shaderCompileVersion
			, IDxcIncludeHandler* includeHandler = nullptr
			, bool isDevShader = false
			, bool isSpirv = false
		);
	};
#endif
}




