#pragma once

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	class ShaderCompiler;
#endif
	class RhiBackendManager;
	class MaterialManager;
	class BaseDataManager;
	class IRhiDevice;
	class IRhiPipelineObject;
	class PipelineTemplate;
	class ShaderCache;
	class RhiPipelineResourceLayout;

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
			, IRhiDevice* rhiDevice
#if defined KEYH_SHADER_COMPILER_ENABLED
			, ShaderCompiler* shaderCompiler
#endif
		);
		~RhiPipelineManager();

	private:
		RhiBackendManager*		_rhiBackendManager = nullptr;
		MaterialManager*		_materialManager = nullptr;
		IRhiDevice*			_rhiDevice = nullptr;
	public:
		using VariantPipelineObjectMap = HashMap<FlyweightStringA, Ptr<IRhiPipelineObject>>;
		using PipelineObjectMap = HashMap<FlyweightStringA, VariantPipelineObjectMap>;

	private:
		PipelineTemplateRegistry	_pipelineTemplateRegistry;
		PipelineObjectMap			_pipelineObjects;
		const RhiPipelineResourceLayout* _pipelineResourceLayout = nullptr;

	public:
		virtual void initialize() override;
		void setPipelineResourceLayout(const RhiPipelineResourceLayout* layout) { _pipelineResourceLayout = layout; }

	private:
		virtual void prepareResourceDirectoryPaths() override;

	private:
		virtual bool isRawDataSupported() const override;
		virtual void collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths) override;

	public:
		void createPipelineTemplateRegistryFromRaw(const StaticStringA& rawPath, PipelineTemplateRegistry& data);
		void importPipelineTemplateRegistry(const StaticStringA& directoryPath, PipelineTemplateRegistry& data);
		IRhiPipelineObject* getPipelineObject(const FlyweightStringA& pipelineName, const FlyweightStringA& variantName = FlyweightStringA::Empty) const;

	private:
		Vector<ShaderCacheEntry> collectShaderCacheEntries(
			const StaticStringA& directoryPath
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
