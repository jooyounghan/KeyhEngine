#include "RhiSystemPch.h"
#include "RhiPipelineManager.h"

namespace keyh
{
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
	{}
}
