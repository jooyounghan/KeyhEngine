#include "RhiSystemPch.h"
#include "IReflectObjectManager.h"

namespace keyh
{
	IReflectObjectManager::IReflectObjectManager(
		const Vector<StaticStringA>& reflectObjectDirectories
		, const utf8* forceRebuildCommandLineName
	)
		: _reflectObjectDirectories(reflectObjectDirectories)
	{
		prepareReflectObjectDirectories();
		prepareForceRebuildFlag(forceRebuildCommandLineName);
	}

	StaticStringA IReflectObjectManager::getBinaryDirectoryPath(const StaticStringA& directoryPath)
	{
		StaticBufferA<kMaxPathLength> binaryDirectoryPath;
		binaryDirectoryPath.format("%s\\Binary", directoryPath.c_str());
		return StaticStringA(binaryDirectoryPath.getBuffer(), binaryDirectoryPath.size());
	}

	StaticStringA IReflectObjectManager::getBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* binaryExtension)
	{
		StaticBufferA<kMaxPathLength> binaryFilePath;
		binaryFilePath.format("%s\\Binary\\%s%s", directoryPath.c_str(), fileName, binaryExtension);
		return StaticStringA(binaryFilePath.getBuffer(), binaryFilePath.size());
	}

	StaticStringA IReflectObjectManager::getRawFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* rawExtension)
	{
		StaticBufferA<kMaxPathLength> rawFilePath;
		rawFilePath.format("%s\\%s%s", directoryPath.c_str(), fileName, rawExtension);
		return StaticStringA(rawFilePath.getBuffer(), rawFilePath.size());
	}

	void IReflectObjectManager::prepareReflectObjectDirectories()
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			FileUtil::createDirectory(reflectObjectDirectory.c_str());
			const StaticStringA binaryDirectoryPath = getBinaryDirectoryPath(reflectObjectDirectory);
			FileUtil::createDirectory(binaryDirectoryPath.c_str());
		}
	}

	void IReflectObjectManager::prepareForceRebuildFlag(const utf8* forceRebuildCommandLineName)
	{
		const CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		if (commandLineManager.isCommandLinesRegistered() == false)
		{
			KEYH_ASSERT_DEV(false, "Command lines are not registered. Please call CommandLineManager::registerCommandLines() before updating force rebuild flag.");
			return;
		}
		_forceRebuildEnabled = commandLineManager.isCommandLinePresent(forceRebuildCommandLineName);
	}
}