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
	void BinaryReflectDeserializer::deserialize(const utf8* filePath, ReflectObjectType* reflectObject)
	{
		ReflectSerializer::deserializeFromBinary(filePath, reflectObject);
	}

	template<typename ReflectObjectType>
	void JsonReflectDeserializer::deserialize(const utf8* filePath, ReflectObjectType* reflectObject)
	{
		ReflectSerializer::deserializeFromJson(filePath, reflectObject);
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	void IReflectObjectLoader<Deserializer>::importReflectObjectFile(
		const StaticStringA& directoryPath, const utf8* fileName, const utf8* extension)
	{
		ReflectObjectType reflectObject;
		const StaticStringA filePath = getRawFilePath(directoryPath.c_str(), fileName, extension);
		Deserializer::deserialize(filePath.c_str(), &reflectObject);
		reflectObject.postDeserialize();
		const FlyweightStringA reflectObjectName(fileName);
		processImportedReflectObject(directoryPath, reflectObjectName, &reflectObject);
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	void IReflectObjectLoader<Deserializer>::importReflectObjectFiles(const utf8* fileName, const utf8* extension)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			importReflectObjectFile<ReflectObjectType>(reflectObjectDirectory, fileName, extension);
		}
	}

	template<typename Deserializer>
	template<typename ReflectObjectType>
	void IReflectObjectLoader<Deserializer>::importReflectObjectFiles(const utf8* extension)
	{
		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const Vector<FileEntry> fileEntries = FileUtil::getFileList(reflectObjectDirectory.c_str(), extension);
			for (const FileEntry& fileEntry : fileEntries)
			{
				importReflectObjectFile<ReflectObjectType>(reflectObjectDirectory, fileEntry._fileStem.c_str(), extension);
			}
		}
	}
}
