#pragma once

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	class ShaderCompiler;
#endif
	class RhiBackendManager;
	class PipelineTemplate;
	class ShaderCache;

	using PipelineTemplateMap = HashMap<FlyweightStringA, Ptr<PipelineTemplate>>;
	class REFLECTIVE(PipelineTemplateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplateRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineTemplates")
		PipelineTemplateMap _pipelineTemplates;

	public:
		inline const PipelineTemplateMap& getPipelineTemplates() const { return _pipelineTemplates; }

	public:
		void mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates);
	};

	struct ShaderCacheEntry
	{
		StaticStringA		_shaderCacheBinaryPath;
		FlyweightStringA	_pipelineName;
		FlyweightStringA	_variantName;
#if defined KEYH_SHADER_COMPILER_ENABLED
		StaticStringA		_variantRawPath;
#endif
	};


	DECLARE_DELEGATE(VariantNamesGetter, const Vector<FlyweightStringA>&, const FlyweightStringA& /*TemplateName*/);

#if defined KEYH_SHADER_COMPILER_ENABLED
	DECLARE_DELEGATE(VariantPathGetter, const StaticStringA&, const FlyweightStringA& /*VariantName*/);
	DECLARE_DELEGATE(VariantIncludeHandlerGetter, IDxcIncludeHandler*, const FlyweightStringA& /*VariantName*/);
#endif

	class RhiPipelineManager
	{
	public:
		RhiPipelineManager(
			RhiBackendManager* rhiBackendManager
#if defined KEYH_SHADER_COMPILER_ENABLED
			, ShaderCompiler* shaderCompiler
#endif
		);
		~RhiPipelineManager();

	private:
		RhiBackendManager*		_rhiBackendManager = nullptr;

	private:
		bool					_forceRebuildPipelineCache = false;
		Vector<StaticStringA>	_pipelineDirectoryPaths;

	public:
		using ShaderCacheMap = HashMap<FlyweightStringA, ShaderCache>;

	private:
		PipelineTemplateRegistry	_pipelineTemplateRegistry;
		ShaderCacheMap				_shaderCacheMap;

	public:
		void initialize();

	private:
		void  updateForceRebuildFlag();

	private:
		StaticStringA getPipelineTemplateRegistryBinaryPath(const StaticStringA& pipelineDirectoryPath);
		StaticStringA getShaderCacheBinaryPath(const StaticStringA& pipelineDirectoryPath);

	private:
		void preparePipelineDirectoryPaths();
		void importPipelineTemplateRegistry(const Vector<StaticStringA>& directoryPaths);

	private:
		Vector<ShaderCacheEntry> collectShaderCacheEntries(
			const StaticStringA& binaryPath
			, const FlyweightStringA& pipelineName
			, const Vector<FlyweightStringA>& variantNames
		);
		void importPipelineTemplate(const StaticStringA& directoryPath, const PipelineTemplateRegistry& pipelineTemplateRegistry);

	private:
		DECLARE_DELEGATE_MEMBER(VariantNamesGetter, _variantNamesGetter, setVariantNamesGetter);
		
#if defined KEYH_SHADER_COMPILER_ENABLED
	private:
		ShaderCompiler* _shaderCompiler = nullptr;
		DECLARE_DELEGATE_MEMBER(VariantPathGetter, _variantRawPathGetter, setVariantRawPathGetter);
		DECLARE_DELEGATE_MEMBER(VariantPathGetter, _variantShaderCachePathGetter, setVariantShaderCachePathGetter);
		DECLARE_DELEGATE_MEMBER(VariantIncludeHandlerGetter, _variantIncludeHandlerGetter, setVariantIncludeHandlerGetter);
#endif

	};
}

#include "generated/RhiPipelineManager.reflect_generated.inl"
