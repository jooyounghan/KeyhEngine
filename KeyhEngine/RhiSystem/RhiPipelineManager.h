#pragma once

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	class ShaderCompiler;
#endif
	class RhiBackendManager;
	class PipelineTemplate;

	using PipelineTemplateMap = HashMap<FlyweightStringA, Ptr<PipelineTemplate>>;
	class REFLECTIVE(PipelineTemplateRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(PipelineTemplateRegistry)

	private:
		KEYH_REFLECT_PROPERTY(PropertyName = "PipelineTemplateMap")
		PipelineTemplateMap _pipelineTemplates;

	public:
		inline const PipelineTemplateMap& getPipelineTemplates() const { return _pipelineTemplates; }

	public:
		void mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates);
	};

	struct REFLECTIVE(ShaderBlob)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderBlob)

	private:
		KEYH_REFLECT_PROPERTY()
		DynamicBuffer<byte> _shaderBlob;

		KEYH_REFLECT_PROPERTY()
		DynamicBuffer<byte> _rootSignatureBlob;

	public:
		const DynamicBuffer<byte>& getShaderBlob() const { return _shaderBlob; }
		const DynamicBuffer<byte>& getRootSignatureBlob() const { return _rootSignatureBlob; }
	};

	struct REFLECTIVE(ShaderCache)
	{
		friend class RhiPipelineManager;

		KEYH_REFLECT_DECLARE_BODY(ShaderCache)

	private:
		KEYH_REFLECT_PROPERTY()
		Vector<ShaderBlob> _shaderBlobs;

	public:
		const Vector<ShaderBlob>& getShaderBlobs() const { return _shaderBlobs; }
	};

	DECLARE_DELEGATE(VariantNamesGetter, Vector<FlyweightStringA>, const FlyweightStringA& /*TemplateName*/);

#if defined KEYH_SHADER_COMPILER_ENABLED
	DECLARE_DELEGATE(VariantIncludeHandlerGetter, IDxcIncludeHandler*, const StaticStringA& /*Path*/, const FlyweightStringA& /*VariantName*/);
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
		void importPipelineTemplate(const StaticStringA& directoryPath, const PipelineTemplateRegistry& pipelineTemplateRegistry);

	private:
		DECLARE_DELEGATE_MEMBER(VariantNamesGetter, _variantNamesGetter, setVariantNamesGetter);
		
#if defined KEYH_SHADER_COMPILER_ENABLED
	private:
		ShaderCompiler* _shaderCompiler = nullptr;
		DECLARE_DELEGATE_MEMBER(VariantIncludeHandlerGetter, _variantIncludeHandlerGetter, setVariantIncludeHandlerGetter);
#endif

	};
}

#include "generated/RhiPipelineManager.reflect_generated.inl"
