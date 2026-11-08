#include "ReflectiveResourceLoader.h"
namespace keyh
{
	template<typename T>
	ReflectiveResourceLoader<T>::ReflectiveResourceLoader(
		const utf8* relativePath
		, const utf8* fileExtension
	)
		: ResourceLoader<T>(fileExtension)
		, BinaryReflectObjectLoader(this->createResourceDirectories(relativePath))
	{
		TypeTrait::requireDerivedFrom<T, IReflectObject>();
	}

	template<typename T>
	void ReflectiveResourceLoader<T>::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		T* loadedRawData = static_cast<T*>(reflectObject);
		Ptr<T> loadedData = makePtr<T>(keyh::move(*loadedRawData));

		ResourceShard<T>& resourceShard = this->getResourceShard(reflectObjectName);
		resourceShard._resourceMap.insert(reflectObjectName, keyh::move(loadedData));
		resourceShard._currentResource = loadedRawData;
	}

	template<typename T>
	void* ReflectiveResourceLoader<T>::loadResource(const FlyweightStringA& resourceName)
	{
		for (const StaticStringA& directory : _reflectObjectDirectories)
		{
			if (importReflectObjectFile<T>(directory, resourceName.c_str(), this->_fileExtension.c_str()))
			{
				return this->getResourceShard(resourceName)._currentResource;
			}
		}
		return nullptr;
	}
}