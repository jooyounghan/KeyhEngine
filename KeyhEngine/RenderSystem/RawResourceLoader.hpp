#include "RawResourceLoader.h"
namespace keyh
{
	template<typename T>
	RawResourceLoader<T>::RawResourceLoader(
		const utf8* relativePath
		, const utf8* fileExtension
	)
		: ResourceLoader<T>(fileExtension)
	{
		_rawResourceDirectories = this->createResourceDirectories(relativePath);
	}

	template<typename T>
	void* RawResourceLoader<T>::loadResourceFromFile(const FlyweightStringA& resourceName)
	{
		for (const StaticStringA& directory : _rawResourceDirectories)
		{
			Ptr<T> loadedData = T::loadFromFile(directory, resourceName.c_str(), this->_fileExtension.c_str());
			if (loadedData != nullptr)
			{
				ResourceShard<T>& resourceShard = this->getResourceShard(resourceName);
				typename ResourceMap<T>::InsertResult result = resourceShard._resourceMap.insert(resourceName, keyh::move(loadedData));

				T* resource = result.value().get();
				if (this->onResourceLoad(resourceName, resource) == false)
				{
					resourceShard._resourceMap.remove(resourceName);
					resourceShard._currentResource = nullptr;
					return nullptr;
				}
				resourceShard._currentResource = resource;

				return resource;
			}
		}
		return nullptr;
	}
}
