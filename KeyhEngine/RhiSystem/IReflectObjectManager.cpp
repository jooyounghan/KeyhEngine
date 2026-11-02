#include "RhiSystemPch.h"
#include "IReflectObjectManager.h"
#include "RhiEnum.h"
#include "RhiBackendManager.h"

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

	constexpr const utf8* binaryDirectoryPathFormat =
#ifdef KEYH_DEV
		"%s\\Binary\\dev";
#else
		"%s\\Binary";
#endif

	constexpr const utf8* binaryFilePathFormat =
#ifdef KEYH_DEV
		"%s\\Binary\\dev\\%s%s";
#else
		"%s\\Binary\\%s%s";
#endif

	constexpr const utf8* backendBinaryDirectoryPathFormat =
#ifdef KEYH_DEV
		"%s\\Binary\\dev\\%s";
#else
		"%s\\Binary\\%s";
#endif

	constexpr const utf8* backendBinaryFilePathFormat =
#ifdef KEYH_DEV
		"%s\\Binary\\dev\\%s\\%s%s";
#else
		"%s\\Binary\\%s\\%s%s";
#endif

	StaticStringA IReflectObjectManager::getBinaryDirectoryPath(const utf8* directoryPath)
	{
		StaticBufferA<kMaxPathLength> binaryDirectoryPath;
		binaryDirectoryPath.format(binaryDirectoryPathFormat, directoryPath);
		return StaticStringA(binaryDirectoryPath.getBuffer(), binaryDirectoryPath.size());
	}

	StaticStringA IReflectObjectManager::getBinaryFilePath(const utf8* directoryPath, const utf8* fileName, const utf8* binaryExtension)
	{
		StaticBufferA<kMaxPathLength> binaryFilePath;
		binaryFilePath.format(binaryFilePathFormat, directoryPath, fileName, binaryExtension);
		return StaticStringA(binaryFilePath.getBuffer(), binaryFilePath.size());
	}

	StaticStringA IReflectObjectManager::getBackendBinaryDirectoryPath(const StaticStringA& directoryPath, EBackendType backendType)
	{
		StaticBufferA<kMaxPathLength> binaryPath;
		binaryPath.format(backendBinaryDirectoryPathFormat, directoryPath.c_str(), RhiBackendManager::getBackendTypeName(backendType).c_str());
		return StaticStringA(binaryPath.getBuffer(), binaryPath.size());
	}

	StaticStringA IReflectObjectManager::getBackendBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* fileExtension, EBackendType backendType)
	{
		StaticBufferA<kMaxPathLength> backendBinaryFilePath;
		backendBinaryFilePath.format(backendBinaryFilePathFormat, directoryPath.c_str(), RhiBackendManager::getBackendTypeName(backendType).c_str(), fileName, fileExtension);
		return StaticStringA(backendBinaryFilePath.getBuffer(), backendBinaryFilePath.size());
	}

	StaticStringA IReflectObjectManager::getRawFilePath(const utf8* directoryPath, const utf8* fileName, const utf8* rawExtension)
	{
		StaticBufferA<kMaxPathLength> rawFilePath;
		rawFilePath.format("%s\\%s%s", directoryPath, fileName, rawExtension);
		return StaticStringA(rawFilePath.getBuffer(), rawFilePath.size());
	}

	bool IReflectObjectManager::isRawFileImportRequired(
		const utf8* binaryFilePath
		, const utf8* rawFilePath
		, const bool isForceRebuildEnabled
	)
	{
		bool isBinaryFileExist = FileUtil::isFileExist(binaryFilePath);

#if defined KEYH_DEV
		const bool isRawFileExist = FileUtil::isFileExist(rawFilePath);

		bool needImportRawFile = (isForceRebuildEnabled == true || isBinaryFileExist == false);
		if (needImportRawFile == false)
		{
			// Check if the raw file is newer than the binary file
			needImportRawFile = isRawFileExist && FileUtil::getFileTimeStamp(binaryFilePath) < FileUtil::getFileTimeStamp(rawFilePath);
		}
		return needImportRawFile;
#else
		return false;
#endif
	}

	void IReflectObjectManager::prepareReflectObjectDirectories()
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			FileUtil::createDirectory(reflectObjectDirectory.c_str());
			const StaticStringA binaryDirectoryPath = getBinaryDirectoryPath(reflectObjectDirectory.c_str());
			FileUtil::createDirectories(binaryDirectoryPath.c_str());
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
