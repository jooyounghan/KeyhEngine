#include "IReflectObjectLoader.h"

namespace keyh
{
	template<typename Deserializer>
	IReflectObjectLoader<Deserializer>::IReflectObjectLoader(
		const Vector<StaticStringA>& reflectObjectDirectories
	)
		: IReflectObjectManager(reflectObjectDirectories)
	{
	}

	template<typename ReflectObjectType>
	bool BinaryReflectDeserializer::deserialize(const utf8* filePath, ReflectObjectType* reflectObject)
	{
		return ReflectSerializer::deserializeFromBinary(filePath, reflectObject);
	}

	template<typename ReflectObjectType>
	bool JsonReflectDeserializer::deserialize(const utf8* filePath, ReflectObjectType* reflectObject)
	{
		return ReflectSerializer::deserializeFromJson(filePath, reflectObject);
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	bool IReflectObjectLoader<Deserializer>::importReflectObjectFile(
		const StaticStringA& directoryPath, const utf8* fileName, const utf8* extension)
	{
		ReflectObjectType reflectObject;
		const StaticStringA filePath = getRawFilePath(directoryPath.c_str(), fileName, extension);
		if (Deserializer::deserialize(filePath.c_str(), &reflectObject) == false)
		{
			return false;
		}

		reflectObject.postDeserialize();
		const FlyweightStringA reflectObjectName(fileName);
		processImportedReflectObject(directoryPath, reflectObjectName, &reflectObject);
		return true;
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	bool IReflectObjectLoader<Deserializer>::importReflectObjectFiles(const utf8* fileName, const utf8* extension)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			if (importReflectObjectFile<ReflectObjectType>(reflectObjectDirectory, fileName, extension) == false)
			{
				return false;
			}
		}
		return true;
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	bool IReflectObjectLoader<Deserializer>::importReflectObjectFiles(const utf8* extension)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const Vector<FileEntry> fileEntries = FileUtil::getFileList(reflectObjectDirectory.c_str(), extension);
			for (const FileEntry& fileEntry : fileEntries)
			{
				if (importReflectObjectFile<ReflectObjectType>(reflectObjectDirectory, fileEntry._fileStem.c_str(), extension) == false)
				{
					return false;
				}
			}
		}
		return true;
	}
}
