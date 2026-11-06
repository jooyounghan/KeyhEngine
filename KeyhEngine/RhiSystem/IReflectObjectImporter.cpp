#include "RhiSystemPch.h"
#include "IReflectObjectImporter.h"

namespace keyh
{
	IReflectObjectImporter::IReflectObjectImporter(
		const Vector<StaticStringA>& reflectObjectDirectories
		, const utf8* forceRebuildCommandLineName
	)
		: IReflectObjectManager(reflectObjectDirectories)
	{
		prepareBinaryDirectories();
		prepareForceRebuildFlag(forceRebuildCommandLineName);
	}

	IReflectObjectImporter::IReflectObjectImporter(
		const Vector<StaticStringA>& reflectObjectDirectories
		, const utf8* forceRebuildCommandLineName
		, EBackendType backendType
	)
		: IReflectObjectManager(reflectObjectDirectories)
	{
		prepareBinaryDirectories(backendType);
		prepareForceRebuildFlag(forceRebuildCommandLineName);
	}

	void IReflectObjectImporter::prepareBinaryDirectories()
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const StaticStringA binaryDirectoryPath = getBinaryDirectoryPath(reflectObjectDirectory.c_str());
			FileUtil::createDirectories(binaryDirectoryPath.c_str());
		}
	}

	void IReflectObjectImporter::prepareBinaryDirectories(EBackendType backendType)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const StaticStringA binaryDirectoryPath = getBackendBinaryDirectoryPath(reflectObjectDirectory, backendType);
			FileUtil::createDirectories(binaryDirectoryPath.c_str());
		}
	}

	bool IReflectObjectImporter::isRawFileImportRequired(
		const utf8* binaryFilePath
		, const utf8* rawFilePath
		, const bool isForceRebuildEnabled
	)
	{
		const bool isBinaryFileExist = FileUtil::isFileExist(binaryFilePath);
#if defined KEYH_DEV
		const bool isRawFileExist = FileUtil::isFileExist(rawFilePath);
		bool needImportRawFile = (isForceRebuildEnabled == true || isBinaryFileExist == false);
		if (needImportRawFile == false)
		{
			needImportRawFile = isRawFileExist && FileUtil::getFileTimeStamp(binaryFilePath) < FileUtil::getFileTimeStamp(rawFilePath);
		}
		return needImportRawFile;
#else
		return false;
#endif
	}

	void IReflectObjectImporter::prepareForceRebuildFlag(const utf8* forceRebuildCommandLineName)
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
