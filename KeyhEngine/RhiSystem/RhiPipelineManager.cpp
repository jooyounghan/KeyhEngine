#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"

#include "PipelineTemplate.h"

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
				KEYH_ASSERT_DEV(false, "Duplicate pipeline template found: %s", templateName.c_str());
				continue;
			}
			else
			{
				_pipelineTemplates.insert(templateName, keyh::move(pipelineTemplate));
			}
		}
		otherPipelineTemplates._pipelineTemplates.clear();
	}

	constexpr const utf8	kShaderCacheBinaryFileExtension[] = "dxil";
	constexpr size_t		kShaderCacheBinaryFileExtensionLength = sizeof(kShaderCacheBinaryFileExtension) - 1;

	static const StaticStringA& addPipelineDirectoryPathsFromFolder(const StaticStringA& folderPath, Vector<StaticStringA>& pipelineDirectoryPaths)
	{
		constexpr const utf8	kPipelineFolderPath[] = "\\Pipeline";
		constexpr size_t		kPipelineFolderPathLength = sizeof(kPipelineFolderPath) - 1;

		StaticBufferA<kMaxPathLength> pipelineDirectoryPath;
		pipelineDirectoryPath.format("%s%s", folderPath.c_str(), kPipelineFolderPath);

		return pipelineDirectoryPaths.emplace_back(pipelineDirectoryPath.getBuffer(), pipelineDirectoryPath.size());
	}

	static StaticStringA getPipelineBinaryPath(const StaticStringA& pipelineDirectoryPath)
	{
		constexpr const utf8	kPipelineBinaryPath[] = "\\Binary";
		constexpr size_t		kPipelineBinaryPathLength = sizeof(kPipelineBinaryPath) - 1;
		StaticBufferA<kMaxPathLength> pipelineBinaryFilePath;
		pipelineBinaryFilePath.format("%s%s", pipelineDirectoryPath.c_str(), kPipelineBinaryPath);
		return StaticStringA(pipelineBinaryFilePath.getBuffer(), pipelineBinaryFilePath.size());
	}

	static StaticStringA getShaderCacheStem(
		const StaticStringA& pipelineName
		, const EShaderStage& shaderStage
		, const StaticStringA& templateName = StaticStringA::Empty
		, const StaticStringA& variantName = StaticStringA::Empty
	)
	{
		constexpr const utf8	kShaderCacheStemSeparator[] = "_";
		constexpr size_t		kShaderCacheStemSeparatorLength = sizeof(kShaderCacheStemSeparator) - 1;

		StaticBufferA<kMaxPathLength> buffer;

		FNV1aHasher hasher;
		StrUtil::uint32ToHexStr(HashUtil::foldHash(hasher.hash(pipelineName)), &buffer);


		StaticBufferA<kMaxPathLength> shaderCacheStem;
		shaderCacheStem.format("%s%s%s", pipelineName.c_str(), kShaderCacheStemSeparator, shaderStage.c_str());
		return StaticStringA(shaderCacheStem.getBuffer(), shaderCacheStem.size());
	}

	RhiPipelineManager::RhiPipelineManager() {}

	RhiPipelineManager::~RhiPipelineManager() {}

	void RhiPipelineManager::initialize()
	{
		if (_templateHandlerGetter.isValid() == false)
		{
			KEYH_ASSERT_DEV(false, "TemplateHandlerGetter is not bound. Please call RhiPipelineManager::setTemplateHandlerGetter() before initializing.");
			return;
		}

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
			pipelineTemplateRegistryBinaryFilePath.format("%s%s%s", directoryPath.c_str(), kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryBinaryExtension);

			bool isPipelineTemplateBinaryLatest = FileUtil::isFileExist(pipelineTemplateRegistryBinaryFilePath.getBuffer());

#if defined KEYH_DEV
			constexpr const utf8	kPipelineTemplateRegistryRawExtension[] = ".json";
			constexpr size_t 		kPipelineTemplateRegistryRawExtensionLength = sizeof(kPipelineTemplateRegistryRawExtension) - 1;

			StaticBufferA<kMaxPathLength> pipelineTemplateRegistryJsonFilePath;
			pipelineTemplateRegistryJsonFilePath.format("%s%s%s", directoryPath.c_str(), kPipelineTemplateRegistryFileStem, kPipelineTemplateRegistryRawExtension);

			isPipelineTemplateBinaryLatest = isPipelineTemplateBinaryLatest || FileUtil::getFileTimeStamp(pipelineTemplateRegistryBinaryFilePath.getBuffer()) >= FileUtil::getFileTimeStamp(pipelineTemplateRegistryJsonFilePath.getBuffer());
#endif

			if (isPipelineTemplateBinaryLatest)
			{
				StringViewA pipelineTemplateRegistryBinaryFilePathView(pipelineTemplateRegistryBinaryFilePath.getBuffer(), pipelineTemplateRegistryBinaryFilePath.size());

				PipelineTemplateRegistry pipelineTemplateRegistry;
				ReflectSerializer::deserializeFromBinary(pipelineTemplateRegistryBinaryFilePathView, &pipelineTemplateRegistry);
				_pipelineTemplateRegistry.mergePipelineTemplates(pipelineTemplateRegistry);
			}
#if defined KEYH_DEV
			else
			{
				StringViewA pipelineTemplateRegistryFilePathView(pipelineTemplateRegistryJsonFilePath.getBuffer(), pipelineTemplateRegistryJsonFilePath.size());
				PipelineTemplateRegistry pipelineTemplateRegistry;
				ReflectSerializer::deserializeFromJson(pipelineTemplateRegistryFilePathView, &pipelineTemplateRegistry);

				// If Binary is not latest, export to binary file
				ReflectSerializer::serializeToBinary(pipelineTemplateRegistryBinaryFilePath.getBuffer(), &pipelineTemplateRegistry);
				_pipelineTemplateRegistry.mergePipelineTemplates(pipelineTemplateRegistry);
			}
#endif
		}
	}

	void RhiPipelineManager::importPipelineTemplate(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			const StaticStringA& pipelineBinaryPath = getPipelineBinaryPath(directoryPath);

			Vector<FileEntry> pipelineTemplateFileEntries = FileUtil::getFileList(directoryPath.c_str(), ".json");
















			//constexpr const utf8	kPipelineTemplateFileExtension[] = ".json";
			//constexpr size_t 		kPipelineTemplateFileExtensionLength = sizeof(kPipelineTemplateFileExtension) - 1;
			//const StaticStringA pipelineBinaryPath = getPipelineBinaryPath(directoryPath);
			//const Vector<FileEntry> rebuildPipelineTemplateFileEntries = FileUtil::collectRebuildFileEntry(directoryPath.c_str(), "pipeline", pipelineBinaryPath.c_str(), kPipelineTemplateFileExtension, _forceRebuildPipelineCache);
			//for (const FileEntry& pipelineTemplateFileEntry : rebuildPipelineTemplateFileEntries)
			//{
			//	const StaticStringA& pipelineTemplateFilePath = pipelineTemplateFileEntry._fileFullPath;
			//	const StaticStringA& pipelineTemplateFileStem = pipelineTemplateFileEntry._fileStem;
			//	PipelineTemplate pipelineTemplate;
			//	StringViewA pipelineTemplateFilePathView(pipelineTemplateFilePath.c_str(), pipelineTemplateFilePath.size());
			//	ReflectSerializer::deserializeFromJson(pipelineTemplateFilePathView, &pipelineTemplate);
			//	pipelineTemplate.initialize();
			//	Ptr<PipelineTemplate> pipelineTemplatePtr = makePtr<PipelineTemplate>(keyh::move(pipelineTemplate));
			//	_pipelineTemplateRegistry.getPipelineTemplates().insert(pipelineTemplateFileStem, keyh::move(pipelineTemplatePtr));
			//}
		}
	}
}
#include "generated/RhiPipelineManager.reflect_generated.cpp.inl"
