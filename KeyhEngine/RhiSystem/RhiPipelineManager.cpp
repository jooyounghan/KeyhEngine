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

	constexpr const utf8	kPipelineTemplateRegistryFileStem[] = "PipelineTemplateRegistry";
	constexpr size_t		kPipelineTemplateRegistryFileStemLength = sizeof(kPipelineTemplateRegistryFileStem) - 1;

	constexpr const utf8	kBinaryPath[] = "Binary";
	constexpr size_t		kBinaryPathLength = sizeof(kBinaryPath) - 1;

	constexpr const utf8	kPipelineTemplateRegistryBinaryExtension[] = ".bin";
	constexpr size_t 		kPipelineTemplateRegistryBinaryExtensionLength = sizeof(kPipelineTemplateRegistryBinaryExtension) - 1;

	constexpr const utf8	kShaderCacheBinaryExtension[] = ".keshader";
	constexpr size_t		kShaderCacheBinaryExtensionLength = sizeof(kShaderCacheBinaryExtension) - 1;

#if defined KEYH_DEV
	constexpr const utf8	kPipelineTemplateRegistryRawExtension[] = ".json";
	constexpr size_t 		kPipelineTemplateRegistryRawExtensionLength = sizeof(kPipelineTemplateRegistryRawExtension) - 1;

	constexpr const utf8	kShaderRawExtension[] = ".hlsl";
	constexpr size_t 		kShaderRawExtensionLength = sizeof(kShaderRawExtension) - 1;

#endif

	static const StaticStringA& addPipelineDirectoryPathsFromFolder(const StaticStringA& folderPath, Vector<StaticStringA>& pipelineDirectoryPaths)
	{
		constexpr const utf8	kPipelineFolderPath[] = "Pipeline";
		constexpr size_t		kPipelineFolderPathLength = sizeof(kPipelineFolderPath) - 1;

		StaticBufferA<kMaxPathLength> pipelineDirectoryPath;
		pipelineDirectoryPath.format("%s\\%s", folderPath.c_str(), kPipelineFolderPath);

		return pipelineDirectoryPaths.emplace_back(pipelineDirectoryPath.getBuffer(), pipelineDirectoryPath.size());
	}

	RhiPipelineManager::RhiPipelineManager(
		RhiBackendManager* rhiBackendManager
#if defined KEYH_SHADER_COMPILER_ENABLED
		, ShaderCompiler* shaderCompiler
#endif
	) 
		: _rhiBackendManager(rhiBackendManager)
#if defined KEYH_SHADER_COMPILER_ENABLED
		, _shaderCompiler(shaderCompiler)
#endif
	{
	
	}

	RhiPipelineManager::~RhiPipelineManager() {}

	void RhiPipelineManager::initialize()
	{
		if (_variantNamesGetter.isValid() == false)
		{
			KEYH_ASSERT_DEV(false, "VariantNamesGetter is not bound. Please call RhiPipelineManager::setVariantNamesGetter() before initializing.");
			return;
		}

#if defined KEYH_SHADER_COMPILER_ENABLED
		if (_variantIncludeHandlerGetter.isValid() == false)
		{
			KEYH_ASSERT_DEV(false, "VariantIncludeHandlerGetter is not bound. Please call RhiPipelineManager::setVariantIncludeHandlerGetter() before initializing.");
			return;
		}
#endif

		updateForceRebuildFlag();

		preparePipelineDirectoryPaths();

		importPipelineTemplateRegistry(_pipelineDirectoryPaths);
	}

	void RhiPipelineManager::updateForceRebuildFlag()
	{
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		if (commandLineManager.isCommandLinesRegistered() == false)
		{
			KEYH_ASSERT_DEV(false, "Command lines are not registered. Please call CommandLineManager::registerCommandLines() before updating force rebuild flag.");
			return;
		}
		_forceRebuildPipelineCache = commandLineManager.isCommandLinePresent("ForceRebuildPipelineCache");

	}

	StaticStringA RhiPipelineManager::getPipelineTemplateRegistryBinaryPath(const StaticStringA& pipelineDirectoryPath)
	{
		StaticBufferA<kMaxPathLength> pipelineBinaryFilePath;
		pipelineBinaryFilePath.format("%s\\%s", pipelineDirectoryPath.c_str(), kBinaryPath);
		return StaticStringA(pipelineBinaryFilePath.getBuffer(), pipelineBinaryFilePath.size());
	}

	StaticStringA RhiPipelineManager::getShaderCacheBinaryPath(const StaticStringA& pipelineDirectoryPath)
	{
		StaticBufferA<kMaxPathLength> pipelineBinaryFilePath;
		pipelineBinaryFilePath.format("%s\\%s\\%s", pipelineDirectoryPath.c_str(), kBinaryPath, _rhiBackendManager->getBackendTypeName().c_str());
		return StaticStringA(pipelineBinaryFilePath.getBuffer(), pipelineBinaryFilePath.size());
	}

	void RhiPipelineManager::preparePipelineDirectoryPaths()
	{
		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		for (const StringViewA& resourcePath : resourcePathManager.getOrderedResourcePaths())
		{
			StaticStringA resourcePathString(resourcePath.c_str(), resourcePath.size());
			addPipelineDirectoryPathsFromFolder(resourcePathString, _pipelineDirectoryPaths);
		}

		for (const StaticStringA& pipelineDirectoryPath : _pipelineDirectoryPaths)
		{
			FileUtil::createDirectory(pipelineDirectoryPath.c_str());

			StaticStringA pipelineBinaryPath = getPipelineTemplateRegistryBinaryPath(pipelineDirectoryPath);
			FileUtil::createDirectory(pipelineBinaryPath.c_str());

			StaticStringA shaderCacheBinaryPath = getShaderCacheBinaryPath(pipelineDirectoryPath);
			FileUtil::createDirectory(shaderCacheBinaryPath.c_str());
		}
	}

	void RhiPipelineManager::importPipelineTemplateRegistry(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			const StaticStringA pipelineBinaryPath = getPipelineTemplateRegistryBinaryPath(directoryPath);
			StaticBufferA<kMaxPathLength> pipelineTemplateRegistryBinaryPath;
			pipelineTemplateRegistryBinaryPath.format("%s\\%s%s", directoryPath.c_str(), kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryBinaryExtension);

			bool isPipelineTemplateBinaryLatest = FileUtil::isFileExist(pipelineTemplateRegistryBinaryPath.getBuffer());

#if defined KEYH_DEV
			StaticBufferA<kMaxPathLength> pipelineTemplateRegistryJsonPath;
			pipelineTemplateRegistryJsonPath.format("%s\\%s%s", directoryPath.c_str(), kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryRawExtension);

			isPipelineTemplateBinaryLatest = isPipelineTemplateBinaryLatest && FileUtil::getFileTimeStamp(pipelineTemplateRegistryBinaryPath.getBuffer()) >= FileUtil::getFileTimeStamp(pipelineTemplateRegistryJsonPath.getBuffer());
#endif

			PipelineTemplateRegistry pipelineTemplateRegistry;
			if (isPipelineTemplateBinaryLatest)
			{
				ReflectSerializer::deserializeFromBinary(pipelineTemplateRegistryBinaryPath.getBuffer(), &pipelineTemplateRegistry);
			}
#if defined KEYH_DEV
			else
			{
				PipelineTemplate pipelineTemplate;
				// Temporary example for testing PipelineTemplate reflection deserialization.
				ReflectSerializer::deserializeFromJson(pipelineTemplateRegistryJsonPath.getBuffer(), &pipelineTemplate);

				pipelineTemplateRegistry._pipelineTemplates.insert(pipelineTemplate.getTemplateName(), keyh::makePtr<PipelineTemplate>(keyh::move(pipelineTemplate)));
				ReflectSerializer::serializeToJson(pipelineTemplateRegistryJsonPath.getBuffer(), &pipelineTemplateRegistry);

				ReflectSerializer::deserializeFromJson(pipelineTemplateRegistryJsonPath.getBuffer(), &pipelineTemplateRegistry);

				// If Binary is not latest, export to binary file
				ReflectSerializer::serializeToBinary(pipelineTemplateRegistryBinaryPath.getBuffer(), &pipelineTemplateRegistry);
			}
#endif
			importPipelineTemplate(directoryPath, pipelineTemplateRegistry);
			_pipelineTemplateRegistry.mergePipelineTemplates(pipelineTemplateRegistry);
		}
	}

	void RhiPipelineManager::importPipelineTemplate(const StaticStringA& directoryPath, const PipelineTemplateRegistry& pipelineTemplateRegistry)
	{
		const StaticStringA binaryPath = getShaderCacheBinaryPath(directoryPath);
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

			const FlyweightStringA& templateName = pipelineTemplate->getTemplateName();
			Vector<FlyweightStringA> variantNames = _variantNamesGetter.invoke(templateName);
			if (variantNames.empty())
			{
				const static FlyweightStringA defaultVariantName = FlyweightStringA("Default");
				variantNames.push_back(defaultVariantName);
			}

			for (const FlyweightStringA& variantName : variantNames)
			{
				StaticBufferA<kMaxPathLength> shaderCacheBinaryPath;
				shaderCacheBinaryPath.format("%s\\%s_%s%s", binaryPath.c_str(), pipelineName.c_str(), variantName.c_str(), kShaderCacheBinaryExtension);

				bool isShaderCacheBinaryLatest = FileUtil::isFileExist(shaderCacheBinaryPath.getBuffer());

#if defined KEYH_DEV
				StaticBufferA<kMaxPathLength> shaderRawPath;
				shaderRawPath.format("%s\\%s_%s%s", directoryPath.c_str(), pipelineName.c_str(), variantName.c_str(), kShaderRawExtension);

				isShaderCacheBinaryLatest = isShaderCacheBinaryLatest || FileUtil::getFileTimeStamp(shaderCacheBinaryPath.getBuffer()) >= FileUtil::getFileTimeStamp(shaderRawPath.getBuffer());
#endif
				ShaderCache shaderCache;
				if (isShaderCacheBinaryLatest)
				{
					ReflectSerializer::deserializeFromBinary(shaderCacheBinaryPath.getBuffer(), &shaderCache);
				}
#if defined KEYH_SHADER_COMPILER_ENABLED
				else
				{
					StaticStringW shaderRawPathW = StaticStringW::toWideString(StaticStringA(shaderRawPath.getBuffer(), shaderRawPath.size()));
					IDxcIncludeHandler* includeHandler = _variantIncludeHandlerGetter.invoke(variantName);
					const Vector<ShaderEntry>& shaderEntryList = pipelineTemplate->getShaderEntryList();
					for (const ShaderEntry& shaderEntry : shaderEntryList)
					{
						const EShaderStage shaderStage = shaderEntry.getStage();
						const StaticStringW& entryName = shaderEntry.getEntryName();
						const StaticStringW& shaderCompileVersion = shaderEntry.getShaderCompileVersion();

						ShaderBinaryData shaderBinaryData = _shaderCompiler->compileShader(
							shaderRawPathW
							, shaderStage
							, entryName
							, shaderCompileVersion
							, includeHandler
						);

						ShaderBlob shaderBlob;
						shaderBlob._shaderBlob.allocate(shaderBinaryData._shaderCacheBlob->GetBufferSize());
						memcpy(shaderBlob._shaderBlob.getBuffer(), shaderBinaryData._shaderCacheBlob->GetBufferPointer(), shaderBinaryData._shaderCacheBlob->GetBufferSize());

						if (shaderBinaryData._rootSignatureCacheBlob != nullptr)
						{
							shaderBlob._rootSignatureBlob.allocate(shaderBinaryData._rootSignatureCacheBlob->GetBufferSize());
							memcpy(shaderBlob._rootSignatureBlob.getBuffer(), shaderBinaryData._rootSignatureCacheBlob->GetBufferPointer(), shaderBinaryData._rootSignatureCacheBlob->GetBufferSize());

						}

						shaderCache._shaderBlobs.push_back(keyh::move(shaderBlob));
					}

					// If Binary is not latest, export to binary file
					ReflectSerializer::serializeToBinary(shaderCacheBinaryPath.getBuffer(), &shaderCache);
				}
#endif
			}
		}
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
