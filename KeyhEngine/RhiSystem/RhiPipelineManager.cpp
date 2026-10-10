#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"
#include "RhiBackendManager.h"

#include "PipelineTemplate.h"
#include "ShaderCache.h"

#if defined KEYH_SHADER_COMPILER_ENABLED
#include "ShaderCompiler.h"
#endif

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(PipelineTemplateRegistry);

	void PipelineTemplateRegistry::mergePipelineTemplates(PipelineTemplateRegistry& otherPipelineTemplates)
	{
		for (HashBucket<FlyweightStringA, Ptr<PipelineTemplate>>& bucket : otherPipelineTemplates._pipelineTemplates)
		{
			const FlyweightStringA& templateName = bucket.key();
			Ptr<PipelineTemplate>& pipelineTemplate = bucket.value();

			PipelineTemplateMap::FindResult findResult = _pipelineTemplates.find(templateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate pipeline template found: %s", templateName.c_str());
				continue;
			}
			else
			{
				FlyweightStringA movedTemplateName = templateName;
				_pipelineTemplates.insert(keyh::move(movedTemplateName), keyh::move(pipelineTemplate));
			}
		}
		otherPipelineTemplates._pipelineTemplates.clear();
	}

	RhiPipelineManager::RhiPipelineManager(
		RhiBackendManager* rhiBackendManager
		, MaterialManager* materialManager
#if defined KEYH_SHADER_COMPILER_ENABLED
		, ShaderCompiler* shaderCompiler
#endif
	) 
		: BaseDataManager("ForceRebuildPipelineCache", "PipelineTemplateRegistry")
		, _rhiBackendManager(rhiBackendManager)
		, _materialManager(materialManager)
#if defined KEYH_SHADER_COMPILER_ENABLED
		, _shaderCompiler(shaderCompiler)
#endif
	{
	
	}

	RhiPipelineManager::~RhiPipelineManager() {}

	void RhiPipelineManager::initialize()
	{
		KEYH_ASSERT_DEV(_materialManager != nullptr, "MaterialManager must be provided before initializing RhiPipelineManager.");
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		_forceRebuildAllPlatformEnable = commandLineManager.isCommandLinePresent("ForceRebuildAllPlatformPipelineCache");
		BaseDataManager::initialize();

		importDataFiles<PipelineTemplateRegistry, RhiPipelineManager, &RhiPipelineManager::createPipelineTemplateRegistryFromRaw, &RhiPipelineManager::importPipelineTemplateRegistry>();
	}

	bool RhiPipelineManager::isForceRebuildEnabled() const
	{
		return BaseDataManager::isForceRebuildEnabled() || _forceRebuildAllPlatformEnable;
	}

	bool RhiPipelineManager::isRawDataSupported() const
	{
#if defined KEYH_SHADER_COMPILER_ENABLED
		return true;
#else
		return false;
#endif
	}

	void RhiPipelineManager::createPipelineTemplateRegistryFromRaw(const StaticStringA& rawPath, PipelineTemplateRegistry& data) 
	{
		ReflectSerializer::deserializeFromJson(rawPath.c_str(), &data); 
	}

	void RhiPipelineManager::importPipelineTemplateRegistry(const StaticStringA& directoryPath, PipelineTemplateRegistry& registry)
	{
		importPipelineTemplate(directoryPath, registry);
		_pipelineTemplateRegistry.mergePipelineTemplates(registry);
	}

	void RhiPipelineManager::collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths)
	{
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		const StaticStringA& engineResourcePath = commandLineManager.getCommandLineArgument("EngineResourcePath");
		StaticBufferA<kMaxPathLength> pipelineDirectoryPath;
		pipelineDirectoryPath.format("%s\\Pipeline", engineResourcePath.c_str());
		directoryPaths.emplace_back(pipelineDirectoryPath.getBuffer(), pipelineDirectoryPath.size());
	}

	void RhiPipelineManager::prepareResourceDirectoryPaths()
	{
		BaseDataManager::prepareResourceDirectoryPaths();
		Vector<EBackendType> backendTypes;
		if (_forceRebuildAllPlatformEnable)
			backendTypes = _rhiBackendManager->getSupportedBackendTypes();
		else
			backendTypes.push_back(_rhiBackendManager->getBackendType());

		for (const StaticStringA& directoryPath : getResourceDirectoryPaths())
		{
			for (const EBackendType backendType : backendTypes)
			{
				const StaticStringA binaryDirectoryPath = _rhiBackendManager->getBackendBinaryDirectoryPath(directoryPath, backendType);
				FileUtil::createDirectory(binaryDirectoryPath.c_str());
			}
		}
	}

	Vector<ShaderCacheEntry> RhiPipelineManager::collectShaderCacheEntries(
		const StaticStringA& directoryPath
		, const FlyweightStringA& pipelineName
		, const Vector<FlyweightStringA>& variantNames
		, EBackendType backendType
	)
	{
		Vector<ShaderCacheEntry> shaderCacheBinaryEntries;
		if (variantNames.empty())
		{
			const StaticStringA shaderCacheBinaryPath = _rhiBackendManager->getBackendBinaryFilePath(directoryPath, pipelineName.c_str(), getShaderCacheExtension(), backendType);
			shaderCacheBinaryEntries.push_back({ shaderCacheBinaryPath, pipelineName, FlyweightStringA::Empty
#if defined KEYH_SHADER_COMPILER_ENABLED	
				, StaticStringA::Empty
#endif		
			});
		}
		else
		{
			for (const FlyweightStringA& variantName : variantNames)
			{
				const StaticStringA& materialDirectoryPath = _materialManager->getMaterialDirectoryPath(variantName);
				const StaticStringA shaderCacheBinaryPath = _rhiBackendManager->getBackendBinaryFilePath(materialDirectoryPath, variantName.c_str(), getShaderCacheExtension(), backendType);
#if defined KEYH_SHADER_COMPILER_ENABLED
				const StaticStringA& variantRawPath = _materialManager->getMaterialHlslFilePath(variantName);
#endif
				shaderCacheBinaryEntries.push_back({ shaderCacheBinaryPath, pipelineName, variantName
#if defined KEYH_SHADER_COMPILER_ENABLED	
					, variantRawPath
#endif
				});
			}
		}
		return shaderCacheBinaryEntries;
	}

	void RhiPipelineManager::importPipelineTemplate(const StaticStringA& directoryPath, const PipelineTemplateRegistry& pipelineTemplateRegistry)
	{
		const PipelineTemplateMap& pipelineTemplates = pipelineTemplateRegistry.getPipelineTemplates();

		for (const HashBucket<FlyweightStringA, Ptr<PipelineTemplate>>& bucket : pipelineTemplates)
		{
			const FlyweightStringA& pipelineName = bucket.key();
			const PipelineTemplate* pipelineTemplate = bucket.value().get();

			ShaderCacheMap::FindResult findResult = _shaderCacheMap.find(pipelineName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate pipeline template found: %s", pipelineName.c_str());
				continue;
			}

			// If the Template has a Variant Name, the binary file for the ShaderCache is stored at the path specified by the VariantIncludeHandler, 
			// which typically corresponds to the project - specific Resource path for the associated Material.
			// If no Variant Name is specified, the binary file is stored in the Pipeline directory under EngineResource.

			const FlyweightStringA& templateName = pipelineTemplate->getTemplateName();
			const Vector<FlyweightStringA>& variantNames = _materialManager->getMaterialVariantNames(templateName);

#if defined KEYH_SHADER_COMPILER_ENABLED
			StaticBufferA<kMaxPathLength> shaderRawPath;
			shaderRawPath.format("%s\\%s%s", directoryPath.c_str(), pipelineName.c_str(), getShaderExtension());
			StaticStringW shaderRawPathW = StaticStringW::toWideString(StaticStringA(shaderRawPath.getBuffer(), shaderRawPath.size()));
			StaticStringW shaderIncludePath = StaticStringW::toWideString(StaticStringA(directoryPath.c_str(), directoryPath.size()));
#endif

			Vector<EBackendType> backendTypes;
			if (_forceRebuildAllPlatformEnable)
				backendTypes = _rhiBackendManager->getSupportedBackendTypes();
			else
				backendTypes.push_back(_rhiBackendManager->getBackendType());

			for (const EBackendType backendType : backendTypes)
			{
				const bool isCurrentBackend = backendType == _rhiBackendManager->getBackendType();
				Vector<ShaderCacheEntry> shaderCacheBinaryEntries = collectShaderCacheEntries(directoryPath, pipelineName, variantNames, backendType);
				for (const ShaderCacheEntry& shaderCacheBinaryEntry : shaderCacheBinaryEntries)
				{
				const StaticStringA& shaderCacheBinaryPath = shaderCacheBinaryEntry._shaderCacheBinaryPath;

				bool isShaderCacheBinaryLatest = isForceRebuildEnabled() == false && FileUtil::isFileExist(shaderCacheBinaryPath.c_str());

#if defined KEYH_SHADER_COMPILER_ENABLED
				const StaticStringA& variantRawPath = shaderCacheBinaryEntry._variantRawPath;
				if (variantRawPath.empty() == false)
				{
					isShaderCacheBinaryLatest = isShaderCacheBinaryLatest && FileUtil::getFileTimeStamp(shaderCacheBinaryPath.c_str()) >= FileUtil::getFileTimeStamp(variantRawPath.c_str());
				}
#endif

				ShaderCache shaderCache;
				if (isShaderCacheBinaryLatest)
				{
					if (isCurrentBackend)
						ReflectSerializer::deserializeFromBinary(shaderCacheBinaryPath.c_str(), &shaderCache);
				}
#if defined KEYH_SHADER_COMPILER_ENABLED
				else
				{
					const FlyweightStringA& variantName = shaderCacheBinaryEntry._variantName;
					IDxcIncludeHandler* includeHandler = variantName.empty() ? 
						ShaderCompiler::getDefaultIncludeHandler() 
						: _materialManager->requestMaterialIncludeHandler(variantName);

					const Vector<ShaderEntry>& shaderEntryList = pipelineTemplate->getShaderEntryList();
					for (const ShaderEntry& shaderEntry : shaderEntryList)
					{
						const EShaderStage shaderStage = shaderEntry.getStage();
						const StaticStringW& entryName = shaderEntry.getEntryName();
						const StaticStringW& shaderCompileVersion = shaderEntry.getShaderCompileVersion();

						ShaderBinaryData shaderBinaryData = _shaderCompiler->compileShader(
							shaderRawPathW
							, shaderIncludePath
							, shaderStage
							, entryName
							, shaderCompileVersion
							, includeHandler
							, false
							, backendType == EBackendType::Vulkan
						);
						if (shaderBinaryData._shaderCacheBlob == nullptr)
						{
							KEYH_ASSERT(false, "DXC failed to produce a shader binary for the requested platform.");
							continue;
						}

						ShaderBlob shaderBlob;
						shaderBlob._shaderBlob.allocate(shaderBinaryData._shaderCacheBlob->GetBufferSize());
						memcpy(shaderBlob._shaderBlob.getBuffer(), shaderBinaryData._shaderCacheBlob->GetBufferPointer(), shaderBinaryData._shaderCacheBlob->GetBufferSize());

						if (shaderBinaryData._rootSignatureCacheBlob != nullptr)
						{
							shaderBlob._rootSignatureBlob.allocate(shaderBinaryData._rootSignatureCacheBlob->GetBufferSize());
							memcpy(shaderBlob._rootSignatureBlob.getBuffer(), shaderBinaryData._rootSignatureCacheBlob->GetBufferPointer(), shaderBinaryData._rootSignatureCacheBlob->GetBufferSize());

						}

						shaderCache._shaderBlobs.insert(shaderStage, keyh::move(shaderBlob));
					}

					ReflectSerializer::serializeToBinary(shaderCacheBinaryPath.c_str(), &shaderCache);
				}
#endif
				}
			}
		}
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
