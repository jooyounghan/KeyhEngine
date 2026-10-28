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
		BinaryType binaryReflectObject;

		const StaticStringA binaryFilePath = getBinaryFilePath(directoryPath.c_str(), fileName, binaryExtension);

#if defined KEYH_DEV
		const StaticStringA rawFilePath = getRawFilePath(directoryPath.c_str(), fileName, rawExtenstion);

		const bool needImportRawFile = isRawFileImportRequired(
			binaryFilePath.c_str()
			, rawFilePath.c_str()
			, _forceRebuildEnabled
		);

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