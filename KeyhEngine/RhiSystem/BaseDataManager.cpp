#include "RhiSystemPch.h"
#include "BaseDataManager.h"

namespace keyh
{
	static constexpr const utf8 kBinaryExtension[] = ".bin";
	static constexpr const utf8 kJsonExtension[] = ".json";
	static constexpr const utf8 kMaterialLayoutExtension[] = ".kem";
	static constexpr const utf8 kMaterialSourceExtension[] = ".material";
	static constexpr const utf8 kShaderCacheExtension[] = ".keshader";
	static constexpr const utf8 kShaderExtension[] = ".hlsl";

	BaseDataManager::BaseDataManager(const utf8* forceRebuildCommandLineName, const utf8* registryFileName)
		: _forceRebuildCommandLineName(forceRebuildCommandLineName)
		, _registryFileName(registryFileName)
	{
	}

	constexpr const utf8* BaseDataManager::getBinaryExtension()			{ return kBinaryExtension; }
	constexpr const utf8* BaseDataManager::getJsonExtension()			{ return kJsonExtension; }
	constexpr const utf8* BaseDataManager::getMaterialLayoutExtension()	{ return kMaterialLayoutExtension; }
	constexpr const utf8* BaseDataManager::getMaterialSourceExtension()	{ return kMaterialSourceExtension; }
	constexpr const utf8* BaseDataManager::getShaderCacheExtension()	{ return kShaderCacheExtension; }
	constexpr const utf8* BaseDataManager::getShaderExtension()			{ return kShaderExtension; }

	void BaseDataManager::initialize()
	{
		prepareForceBuildFlag();
		prepareResourceDirectoryPaths();
	}

	void BaseDataManager::prepareResourceDirectoryPaths()
	{
		collectResourceDirectoryPaths(_resourceDirectoryPaths);
		for (const StaticStringA& directoryPath : _resourceDirectoryPaths)
		{
			FileUtil::createDirectory(directoryPath.c_str());
			const StaticStringA binaryDirectoryPath = getBinaryDirectoryPath(directoryPath);
			FileUtil::createDirectory(binaryDirectoryPath.c_str());
		}
	}

	void BaseDataManager::prepareForceBuildFlag()
	{
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		if (commandLineManager.isCommandLinesRegistered() == false)
		{
			KEYH_ASSERT_DEV(false, "Command lines are not registered. Please call CommandLineManager::registerCommandLines() before updating force rebuild flag.");
			return;
		}
		_forceRebuildEnabled = commandLineManager.isCommandLinePresent(_forceRebuildCommandLineName);
	}

	const Vector<StaticStringA>& BaseDataManager::getResourceDirectoryPaths() const { return _resourceDirectoryPaths; }
	bool BaseDataManager::isForceRebuildEnabled() const { return _forceRebuildEnabled; }

	StaticStringA BaseDataManager::getBinaryDirectoryPath(const StaticStringA& directoryPath)
	{
		StaticBufferA<kMaxPathLength> binaryDirectoryPath;
		binaryDirectoryPath.format("%s\\Binary", directoryPath.c_str());
		return StaticStringA(binaryDirectoryPath.getBuffer(), binaryDirectoryPath.size());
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
