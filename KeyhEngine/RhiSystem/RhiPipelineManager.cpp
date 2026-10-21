#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"
#include "RhiBackendManager.h"

#include "PipelineTemplate.h"
#include "ShaderCache.h"
#include "IRhiDevice.h"
#include "IRhiPipelineObject.h"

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
		, IRhiDevice* rhiDevice
#if defined KEYH_SHADER_COMPILER_ENABLED
		, ShaderCompiler* shaderCompiler
#endif
	) 
		: BaseDataManager("ForceRebuildPipelineCache", "PipelineTemplateRegistry")
		, _rhiBackendManager(rhiBackendManager)
		, _materialManager(materialManager)
		, _rhiDevice(rhiDevice)
#if defined KEYH_SHADER_COMPILER_ENABLED
		, _shaderCompiler(shaderCompiler)
#endif
	{
	
	}

	RhiPipelineManager::~RhiPipelineManager() {}

	void RhiPipelineManager::initialize()
	{
		KEYH_ASSERT_DEV(_materialManager != nullptr, "MaterialManager must be provided before initializing RhiPipelineManager.");
		KEYH_ASSERT_DEV(_rhiBackendManager != nullptr, "RhiBackendManager must be provided before initializing RhiPipelineManager.");
		KEYH_ASSERT_DEV(_rhiDevice != nullptr, "An initialized IRhiDevice must be provided before initializing RhiPipelineManager.");
		if (_materialManager == nullptr || _rhiBackendManager == nullptr || _rhiDevice == nullptr)
			return;

		BaseDataManager::initialize();

		importDataFiles<PipelineTemplateRegistry, RhiPipelineManager, &RhiPipelineManager::createPipelineTemplateRegistryFromRaw, &RhiPipelineManager::importPipelineTemplateRegistry>();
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

	IRhiPipelineObject* RhiPipelineManager::getPipelineObject(const FlyweightStringA& pipelineName, const FlyweightStringA& variantName) const
	{
		PipelineObjectMap::ConstFindResult pipelineFindResult = _pipelineObjects.find(pipelineName);
		if (pipelineFindResult.isFound() == false)
			return nullptr;

		const VariantPipelineObjectMap& variantPipelineObjects = *pipelineFindResult.value();
		VariantPipelineObjectMap::ConstFindResult variantFindResult = variantPipelineObjects.find(variantName);
		return variantFindResult.isFound() ? variantFindResult.value()->get() : nullptr;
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
		for (const StaticStringA& directoryPath : getResourceDirectoryPaths())
		{
			const StaticStringA binaryDirectoryPath = _rhiBackendManager->getBackendBinaryDirectoryPath(directoryPath, _rhiBackendManager->getBackendType());
			FileUtil::createDirectory(binaryDirectoryPath.c_str());
		}
	}

	Vector<ShaderCacheEntry> RhiPipelineManager::collectShaderCacheEntries(
		const StaticStringA& directoryPath
		, const FlyweightStringA& pipelineName
		, const Vector<FlyweightStringA>& variantNames
	)
	{
		Vector<ShaderCacheEntry> shaderCacheBinaryEntries;
		if (variantNames.empty())
		{
			const StaticStringA shaderCacheBinaryPath = _rhiBackendManager->getBackendBinaryFilePath(directoryPath, pipelineName.c_str(), kShaderCacheExtension, _rhiBackendManager->getBackendType());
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
				StaticBufferA<kMaxPathLength> shaderCacheFileName;
				shaderCacheFileName.format("%s_%s", pipelineName.c_str(), variantName.c_str());
				const StaticStringA shaderCacheBinaryPath = _rhiBackendManager->getBackendBinaryFilePath(
					materialDirectoryPath
					, shaderCacheFileName.getBuffer()
					, kShaderCacheExtension
					, _rhiBackendManager->getBackendType()
				);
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

			PipelineObjectMap::FindResult pipelineObjectFindResult = _pipelineObjects.find(pipelineName);
			if (pipelineObjectFindResult.isFound() == true)
			{
				KEYH_ASSERT_DEV_ARGS(false, "Duplicate pipeline template found: %s", pipelineName.c_str());
				continue;
			}

			// Variant shader caches are stored beside their material resources. A cache includes the pipeline name to keep different pipelines separate.
			// Templates without variants store their cache in the EngineResource Pipeline directory.

			const FlyweightStringA& templateName = pipelineTemplate->getTemplateName();
			const Vector<FlyweightStringA>& variantNames = _materialManager->getMaterialVariantNames(templateName);

#if defined KEYH_SHADER_COMPILER_ENABLED
			StaticBufferA<kMaxPathLength> shaderRawPath;
			shaderRawPath.format("%s\\%s%s", directoryPath.c_str(), pipelineName.c_str(), kShaderExtension);
			const StaticStringA shaderRawPathA(shaderRawPath.getBuffer(), shaderRawPath.size());
#endif

			Vector<ShaderCacheEntry> shaderCacheBinaryEntries = collectShaderCacheEntries(directoryPath, pipelineName, variantNames);
			for (const ShaderCacheEntry& shaderCacheBinaryEntry : shaderCacheBinaryEntries)
			{
				const StaticStringA& shaderCacheBinaryPath = shaderCacheBinaryEntry._shaderCacheBinaryPath;
				const FlyweightStringA& variantName = shaderCacheBinaryEntry._variantName;

				ShaderCache shaderCache;
#if defined KEYH_SHADER_COMPILER_ENABLED
				KEYH_ASSERT(_shaderCompiler != nullptr, "ShaderCompiler must be provided before loading a shader cache.");
				if (_shaderCompiler == nullptr || _shaderCompiler->loadShaderCache(shaderRawPathA, directoryPath,
					shaderCacheBinaryPath, shaderCacheBinaryEntry._variantRawPath, *pipelineTemplate,
					isForceRebuildEnabled(), shaderCache) == false)
					continue;
#else
				if (ShaderCache::loadFromBinary(shaderCacheBinaryPath, shaderCache) == false)
					continue;
#endif
				Ptr<IRhiPipelineObject> pipelineObject = _rhiDevice->createPipeline(
					pipelineTemplate, &shaderCache, _pipelineResourceLayout);
				if (pipelineObject == nullptr || pipelineObject->isValid() == false)
				{
					KEYH_ASSERT_DEV(false, "Failed to create a pipeline object from the active backend shader cache.");
					continue;
				}

				PipelineObjectMap::FindResult pipelineObjectFindResult = _pipelineObjects.find(pipelineName);
				if (pipelineObjectFindResult.isFound())
				{
					pipelineObjectFindResult.value()->insert(variantName, keyh::move(pipelineObject));
				}
				else
				{
					VariantPipelineObjectMap variantPipelineObjects;
					variantPipelineObjects.insert(variantName, keyh::move(pipelineObject));
					_pipelineObjects.insert(pipelineName, keyh::move(variantPipelineObjects));
				}
			}
		}
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
