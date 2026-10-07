#pragma once

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	class ShaderCompiler;
#endif
	class RhiBackendManager;
	class MaterialManager;
	class BaseDataManager;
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


	class RhiPipelineManager : public BaseDataManager
	{
	public:
		RhiPipelineManager(
			RhiBackendManager* rhiBackendManager
			, MaterialManager* materialManager
#if defined KEYH_SHADER_COMPILER_ENABLED
			, ShaderCompiler* shaderCompiler
#endif
		);
		~RhiPipelineManager();

	private:
		RhiBackendManager*		_rhiBackendManager = nullptr;
		MaterialManager*		_materialManager = nullptr;
	public:
		using ShaderCacheMap = HashMap<FlyweightStringA, ShaderCache>;

	private:
		PipelineTemplateRegistry	_pipelineTemplateRegistry;
		ShaderCacheMap				_shaderCacheMap;

	public:
		void initialize();

	private:
		bool isRawDataSupported() const override;
		void collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths) override;

	public:
		void createPipelineTemplateRegistryFromRaw(const StaticStringA& rawPath, PipelineTemplateRegistry& data);
		void importPipelineTemplateRegistry(const StaticStringA& directoryPath, PipelineTemplateRegistry& data);

	private:
		Vector<ShaderCacheEntry> collectShaderCacheEntries(
			const StaticStringA& binaryPath
			, const FlyweightStringA& pipelineName
			, const Vector<FlyweightStringA>& variantNames
		);
		void importPipelineTemplate(const StaticStringA& directoryPath, const PipelineTemplateRegistry& pipelineTemplateRegistry);

#if defined KEYH_SHADER_COMPILER_ENABLED
	private:
		ShaderCompiler* _shaderCompiler = nullptr;
#endif

	};
}

#include "generated/RhiPipelineManager.reflect_generated.inl"
