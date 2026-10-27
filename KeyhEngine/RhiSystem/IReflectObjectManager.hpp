#include "IReflectObjectManager.h"
namespace keyh
{
	template<typename RawType, typename BinaryType>
	void IReflectObjectManager::importReflectObjectFile(
		const StaticStringA& directoryPath
		, const utf8* fileName
		, const utf8* rawExtenstion
		, const utf8* binaryExtension
	)
	{
		const bool isForceRebuildEnabled = _forceRebuildEnabled;

		const StaticStringA binaryFilePath = getBinaryFilePath(directoryPath, fileName, binaryExtension);
		bool isBinaryFileExist = FileUtil::isFileExist(binaryFilePath.c_str());

		BinaryType binaryReflectObject;
#if defined KEYH_DEV
		const StaticStringA rawFilePath = getRawFilePath(reflectObjectDirectory, fileName, rawExtenstion);
		const bool isRawFileExist = FileUtil::isFileExist(rawFilePath.c_str());

		bool needImportRawFile = (isForceRebuildEnabled == true || isBinaryFileExist == false);
		if (needImportRawFile == false)
		{
			// Check if the raw file is newer than the binary file
			needImportRawFile = isRawFileExist && FileUtil::getFileTimeStamp(binaryFilePath.c_str()) < FileUtil::getFileTimeStamp(rawFilePath.c_str());
		}

		if (needImportRawFile)
		{
			if constexpr (IsSame_v<RawType, BinaryType> == false)
			{
				RawType rawReflectObject;
				ReflectSerializer::deserializeFromJson(rawFilePath.c_str(), &rawReflectObject);
				rawReflectObject.postDeserialize();
				RuntimeBuilder::build<RawType, BinaryType>(rawReflectObject, binaryReflectObject);
			}
			else
			{
				ReflectSerializer::deserializeFromJson(rawFilePath.c_str(), &binaryReflectObject);
			}

			ReflectSerializer::serializeToBinary(binaryFilePath.c_str(), &binaryReflectObject);
		}
		else
#endif
		{
			KEYH_ASSERT_DEV_ARGS(isBinaryFileExist, "Binary file does not exist: %s", binaryFilePath.c_str());
			ReflectSerializer::deserializeFromBinary(binaryFilePath.c_str(), &binaryReflectObject);
		}

		binaryReflectObject.postDeserialize();
		const FlyweightStringA reflectObjectName(fileName);
		processImportedReflectObject(directoryPath, reflectObjectName, &binaryReflectObject);
	}

	template<typename ReflectObjectType>
	void IReflectObjectManager::importReflectObjectFile(
		const StaticStringA& directoryPath
		, const utf8* fileName
		, const utf8* rawExtenstion
		, const utf8* binaryExtension
	)
	{
		return importReflectObjectFiles<ReflectObjectType, ReflectObjectType>(directoryPath, fileName, rawExtenstion, binaryExtension);
	}

	template<typename RawType, typename BinaryType>
	void IReflectObjectManager::importReflectObjectFiles(
		const utf8* fileName
		, const utf8* rawExtenstion
		, const utf8* binaryExtension
	)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			importReflectObjectFile<RawType, BinaryType>(reflectObjectDirectory, fileName, rawExtenstion, binaryExtension);
		}
	}

	template<typename RawType, typename BinaryType>
	void IReflectObjectManager::importReflectObjectFiles(const utf8* rawExtenstion, const utf8* binaryExtension)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const Vector<FileEntry> fileEntries
#if defined KEYH_DEV
				= FileUtil::getFileList(reflectObjectDirectory.c_str(), rawExtenstion);
#else
				= FileUtil::getFileList(reflectObjectDirectory.c_str(), binaryExtension);
#endif

			for (const FileEntry& fileEntry : fileEntries)
			{
				importReflectObjectFile<RawType, BinaryType>(reflectObjectDirectory, fileEntry._fileStem.c_str(), rawExtenstion, binaryExtension);
			}
		}
	}

	template<typename ReflectObjectType>
	void IReflectObjectManager::importReflectObjectFiles(const utf8* fileName, const utf8* rawExtenstion, const utf8* binaryExtension)
	{
		return importReflectObjectFiles<ReflectObjectType, ReflectObjectType>(fileName, rawExtenstion, binaryExtension);
	}

	template<typename ReflectObjectType>
	void keyh::IReflectObjectManager::importReflectObjectFiles(const utf8* rawExtenstion, const utf8* binaryExtension)
	{
		return importReflectObjectFiles<ReflectObjectType, ReflectObjectType>(rawExtenstion, binaryExtension);
	}
}