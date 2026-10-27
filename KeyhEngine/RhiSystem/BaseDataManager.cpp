#include "RhiSystemPch.h"
#include "BaseDataManager.h"

namespace keyh
{
	BaseDataManager::BaseDataManager(const utf8* forceRebuildCommandLineName, const utf8* registryFileName)
		: _forceRebuildCommandLineName(forceRebuildCommandLineName)
		, _registryFileName(registryFileName)
	{
	}

	void BaseDataManager::initialize()
	{
		prepareForceBuildFlag();
		prepareResourceDirectoryPaths();
	}

	StaticStringA BaseDataManager::getRegistryBinaryPath(const StaticStringA& directoryPath, const utf8* binaryExtension)
	{
		StaticBufferA<kMaxPathLength> binaryPath;
		binaryPath.format("%s\\Binary\\%s%s", directoryPath.c_str(), _registryFileName, binaryExtension);
		return StaticStringA(binaryPath.getBuffer(), binaryPath.size());
	}

	StaticStringA BaseDataManager::getBinaryFilePath(const StaticStringA& directoryPath, const utf8* fileName, const utf8* binaryExtension)
	{
		StaticBufferA<kMaxPathLength> binaryPath;
		binaryPath.format("%s\\Binary\\%s%s", directoryPath.c_str(), fileName, binaryExtension);
		return StaticStringA(binaryPath.getBuffer(), binaryPath.size());
	}

	StaticStringA BaseDataManager::getBackendBinaryDirectoryPath(const StaticStringA& directoryPath, const StaticStringA& backendName)
	{
		StaticBufferA<kMaxPathLength> binaryPath;
		binaryPath.format("%s\\Binary\\%s", directoryPath.c_str(), backendName.c_str());
		return StaticStringA(binaryPath.getBuffer(), binaryPath.size());
	}
}
