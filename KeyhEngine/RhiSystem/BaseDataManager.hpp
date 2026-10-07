#pragma once

namespace keyh
{
	template <typename DataType, typename DerivedType, void (DerivedType::*CreateFromRawFunction)(const StaticStringA&, DataType&), void (DerivedType::*ImportFunction)(const StaticStringA&, DataType&)>
	void BaseDataManager::importDataFiles()
	{
		const utf8* rawExtension = getJsonExtension();
		const bool forceRebuild = isForceRebuildEnabled();
		const bool supportsRawData = isRawDataSupported();

		for (const StaticStringA& directoryPath : getResourceDirectoryPaths())
		{
			const StaticStringA binaryPath = getRegistryBinaryPath(directoryPath, getBinaryExtension());
			StaticBufferA<kMaxPathLength> rawPath;
			rawPath.format("%s\\%s%s", directoryPath.c_str(), _registryFileName, rawExtension);

			DataType data;
			const StaticStringA rawFilePath(rawPath.getBuffer(), rawPath.size());
			bool isLatest = forceRebuild == false && FileUtil::isFileExist(binaryPath.c_str());
			if (supportsRawData)
				isLatest = isLatest && FileUtil::getFileTimeStamp(binaryPath.c_str()) >= FileUtil::getFileTimeStamp(rawFilePath.c_str());

			if (isLatest)
			{
				ReflectSerializer::deserializeFromBinary(binaryPath.c_str(), &data);
			}
			else if (supportsRawData)
			{
				(static_cast<DerivedType*>(this)->*CreateFromRawFunction)(rawFilePath, data);
				ReflectSerializer::serializeToBinary(binaryPath.c_str(), &data);
			}

			(static_cast<DerivedType*>(this)->*ImportFunction)(directoryPath, static_cast<DataType&>(data));
		}
	}

	template <typename DataType, typename DerivedType, void (DerivedType::*CreateFromRawFunction)(const StaticStringA&, DataType&)>
	void BaseDataManager::loadDataFile(const StaticStringA& binaryPath, const StaticStringA& rawPath, DataType* data)
	{
		const bool supportsRawData = isRawDataSupported();
		bool isLatest = isForceRebuildEnabled() == false && FileUtil::isFileExist(binaryPath.c_str());
		if (supportsRawData)
			isLatest = isLatest && FileUtil::getFileTimeStamp(binaryPath.c_str()) >= FileUtil::getFileTimeStamp(rawPath.c_str());

		if (isLatest)
		{
			ReflectSerializer::deserializeFromBinary(binaryPath.c_str(), data);
		}
		else if (supportsRawData)
		{
			(static_cast<DerivedType*>(this)->*CreateFromRawFunction)(rawPath, *data);
			ReflectSerializer::serializeToBinary(binaryPath.c_str(), data);
		}
	}
}
