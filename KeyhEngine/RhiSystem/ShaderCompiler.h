#pragma once

#include "RhiShaderReflectLayout.h"
namespace keyh
{
	class ShaderCache;
	class PipelineTemplate;

	// Shader Compiler는 DXC Compiler + HLSL를 기반으로 하기에 
	// Window를 위한 클래스로 설계

#if defined KEYH_SHADER_COMPILER_ENABLED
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
		inline static IDxcIncludeHandler*	getDefaultIncludeHandler() { return _defaultIncludeHandler.Get(); }

	public:
		void initialize();
		bool loadShaderCache(const StaticStringA& shaderFilePath, const StaticStringA& shaderIncludePath, const StaticStringA& binaryFilePath,
			const StaticStringA& variantFilePath, const PipelineTemplate& pipelineTemplate,
			bool forceRebuild, ShaderCache& shaderCache);

	public:
		ShaderBinaryData compileShader(
			const StaticStringW& shaderFilePath
			, const StaticStringW& shaderIncludePath
			, EShaderStage shaderStage
			, const StaticStringW& entryPoint
			, const StaticStringW& shaderCompileVersion
			, IDxcIncludeHandler* includeHandler = nullptr
			, bool isDevShader = false
		);

	private:
		Microsoft::WRL::ComPtr<IDxcIncludeHandler> createMaterialIncludeHandler(const StaticStringA& variantFilePath);
	};
#endif
}
