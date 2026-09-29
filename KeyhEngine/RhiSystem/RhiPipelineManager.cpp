#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"

#include "PipelineTemplate.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(PipelineObjectRegistry);

	void PipelineObjectRegistry::mergePipelineTemplates(PipelineTemplateMap& otherPipelineTemplates)
	{
		for (HashBucket<FlyweightStringA, Ptr<PipelineTemplate>>& bucket : otherPipelineTemplates)
		{
			const FlyweightStringA& templateName = bucket.key();
			Ptr<PipelineTemplate>& pipelineTemplate = bucket.value();

			PipelineTemplateMap::FindResult findResult = _pipelineTemplates.find(templateName);
			if (findResult.isFound() == true)
			{
				KEYH_ASSERT_DEV(false, "Duplicate pipeline template found: %s", templateName.c_str());
				continue;
			}
			else
			{
				_pipelineTemplates.insert(templateName, keyh::move(pipelineTemplate));
			}
		}
	}

	static const StaticStringA& addPipelineDirectoryPathsFromFolder(const StaticStringA& folderPath, Vector<StaticStringA>& pipelineDirectoryPaths)
	{
		constexpr const utf8	kPipelineFolderPath[] = "\\Pipeline";
		constexpr size_t		kPipelineFolderPathLength = sizeof(kPipelineFolderPath) - 1;

		StaticBufferA<kMaxPathLength> pipelineDirectoryPath;
		pipelineDirectoryPath.write(folderPath.c_str(), folderPath.size());
		pipelineDirectoryPath.write(kPipelineFolderPath, kPipelineFolderPathLength);

		return pipelineDirectoryPaths.emplace_back(pipelineDirectoryPath.getBuffer(), pipelineDirectoryPath.size());
	}

	static StaticStringA getPipelineBinaryPath(const StaticStringA& pipelineDirectoryPath)
	{
		constexpr const utf8	kPipelineBinaryPath[] = "\\Binary";
		constexpr size_t		kPipelineBinaryPathLength = sizeof(kPipelineBinaryPath) - 1;
		StaticBufferA<kMaxPathLength> pipelineBinaryFilePath;
		pipelineBinaryFilePath.write(pipelineDirectoryPath.c_str(), pipelineDirectoryPath.size());
		pipelineBinaryFilePath.write(kPipelineBinaryPath, kPipelineBinaryPathLength);
		return StaticStringA(pipelineBinaryFilePath.getBuffer(), pipelineBinaryFilePath.size());
	}

	RhiPipelineManager::RhiPipelineManager()
	{
		updateForceRebuildFlag();

		preparePipelineDirectoryPaths();

		importPipelineTemplateRegistry(_pipelineDirectoryPaths);
	}

	RhiPipelineManager::~RhiPipelineManager()
	{}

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

	void RhiPipelineManager::preparePipelineDirectoryPaths()
	{
		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		const StaticStringA& commonResourcePath = resourcePathManager.getCommonResourcePath();
		addPipelineDirectoryPathsFromFolder(commonResourcePath, _pipelineDirectoryPaths);

		const StaticStringA& projectResourcePath = resourcePathManager.getProjectResourcePath();
		addPipelineDirectoryPathsFromFolder(projectResourcePath, _pipelineDirectoryPaths);

		for (const StaticStringA& pipelineDirectoryPath : _pipelineDirectoryPaths)
		{
			FileUtil::createDirectory(pipelineDirectoryPath.c_str());

			StaticStringA pipelineBinaryPath = getPipelineBinaryPath(pipelineDirectoryPath);
			FileUtil::createDirectory(pipelineBinaryPath.c_str());
		}
	}

	void RhiPipelineManager::importPipelineTemplateRegistry(const Vector<StaticStringA>&directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			constexpr const utf8	kPipelineTemplateRegistryFileStem[] = "\\PipelineTemplateRegistry";
			constexpr size_t		kPipelineTemplateRegistryFileStemLength = sizeof(kPipelineTemplateRegistryFileStem) - 1;

			constexpr const utf8	kPipelineTemplateRegistryBinaryExtension[] = ".bin";
			constexpr size_t 		kPipelineTemplateRegistryBinaryExtensionLength = sizeof(kPipelineTemplateRegistryBinaryExtension) - 1;

			const StaticStringA pipelineBinaryPath = getPipelineBinaryPath(directoryPath);
			StaticBufferA<kMaxPathLength> pipelineTemplateRegistryBinaryFilePath;
			pipelineTemplateRegistryBinaryFilePath.write(directoryPath.c_str(), directoryPath.size());
			pipelineTemplateRegistryBinaryFilePath.write(kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryFileStemLength);
			pipelineTemplateRegistryBinaryFilePath.write(kPipelineTemplateRegistryBinaryExtension, kPipelineTemplateRegistryBinaryExtensionLength);

			bool isPipelineTemplateBinaryLatest = FileUtil::isFileExist(pipelineTemplateRegistryBinaryFilePath.getBuffer());

#if defined KEYH_DEV
			constexpr const utf8	kPipelineTemplateRegistryRawExtension[] = ".json";
			constexpr size_t 		kPipelineTemplateRegistryRawExtensionLength = sizeof(kPipelineTemplateRegistryRawExtension) - 1;

			StaticBufferA<kMaxPathLength> pipelineTemplateRegistryJsonFilePath;
			pipelineTemplateRegistryJsonFilePath.write(directoryPath.c_str(), directoryPath.size());
			pipelineTemplateRegistryJsonFilePath.write(kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryFileStemLength);
			pipelineTemplateRegistryJsonFilePath.write(kPipelineTemplateRegistryRawExtension, kPipelineTemplateRegistryRawExtensionLength);

			isPipelineTemplateBinaryLatest = isPipelineTemplateBinaryLatest || FileUtil::getFileTimeStamp(pipelineTemplateRegistryBinaryFilePath.getBuffer()) >= FileUtil::getFileTimeStamp(pipelineTemplateRegistryJsonFilePath.getBuffer());
#endif

			if (isPipelineTemplateBinaryLatest)
			{
				StringViewA pipelineTemplateRegistryBinaryFilePathView(pipelineTemplateRegistryBinaryFilePath.getBuffer(), pipelineTemplateRegistryBinaryFilePath.size());

				MaterialLayoutRegistry pipelineTemplateRegistry;
				ReflectSerializer::deserializeFromBinary(pipelineTemplateRegistryBinaryFilePathView, &pipelineTemplateRegistry);
				_materialLayoutRegistry->mergeMaterialGroupTables(pipelineTemplateRegistry.getMaterialGroupTables());
			}
#if defined KEYH_DEV
			else
			{
				StringViewA pipelineTemplateRegistryFilePathView(pipelineTemplateRegistryJsonFilePath.getBuffer(), pipelineTemplateRegistryJsonFilePath.size());
				MaterialLayoutRegistry pipelineTemplateRegistry;
				ReflectSerializer::deserializeFromJson(pipelineTemplateRegistryFilePathView, &pipelineTemplateRegistry);

				// If Binary is not latest, export to binary file
				ReflectSerializer::serializeToBinary(pipelineTemplateRegistryBinaryFilePath.getBuffer(), &pipelineTemplateRegistry);
				_materialLayoutRegistry->mergeMaterialGroupTables(materialLayoutRegistry.getMaterialGroupTables());
			}
#endif
		}
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
