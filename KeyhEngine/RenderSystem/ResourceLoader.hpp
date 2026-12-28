#include "ResourceLoader.h"
namespace keyh
{
	template<typename T>
	ResourceHandle<T>::ResourceHandle(
		T* resource
		, const FlyweightStringA& resourceName
		, ResourceLoader<T>* resourceLoader
	)
		: _resource(resource)
		, _resourceName(resourceName)
		, _resourceLoader(resourceLoader)
	{
		KEYH_ASSERT(_resourceLoader != nullptr, "ResourceHandle requires its resource loader at construction.");
	}

	template<typename T>
	ResourceHandle<T>::~ResourceHandle()
	{
		if (_resource != nullptr)
			_resourceLoader->releaseResource(_resourceName);
	}

	template<typename T>
	ResourceHandle<T>::ResourceHandle(ResourceHandle<T>&& other) noexcept
		: _resource(other._resource)
		, _resourceName(keyh::move(other._resourceName))
		, _resourceLoader(other._resourceLoader)
	{
		other._resource = nullptr;
		other._resourceLoader = nullptr;
	}

	template<typename T>
	ResourceHandle<T>& ResourceHandle<T>::operator=(ResourceHandle<T>&& other) noexcept
	{
		if (this != &other)
		{
			_resource = other._resource;
			_resourceName = keyh::move(other._resourceName);
			_resourceLoader = other._resourceLoader;

			other._resource = nullptr;
			other._resourceLoader = nullptr;
		}
		return *this;
	}

	template<typename T>
	ResourceLoader<T>::ResourceLoader(const utf8* fileExtension)
		: IResourceLoader()
		, _fileExtension(fileExtension)
	{}

	template<typename T>
	Vector<StaticStringA> ResourceLoader<T>::createResourceDirectories(const utf8* relativePath)
	{
		Vector<StaticStringA> resourceDirectories;

		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		const Vector<StringViewA>& orderedResourcePaths = resourcePathManager.getOrderedResourcePaths();
		for (const StringViewA& resourcePath : orderedResourcePaths)
		{
			StaticBufferA<kMaxPathLength> resourceDirectoryBuffer;
			resourceDirectoryBuffer.format("%s\\%s", resourcePath.data(), relativePath);
			resourceDirectories.push_back(StaticStringA(resourceDirectoryBuffer.getBuffer(), resourceDirectoryBuffer.size()));
		}

		return resourceDirectories;
	}

	template<typename T>
	ResourceHandle<T> ResourceLoader<T>::requestResource(const FlyweightStringA& resourceName)
	{
		T* result = nullptr;
		if (this->findOrLoadResource(resourceName, reinterpret_cast<void**>(&result)) == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Failed to load resource: %s", resourceName.c_str());
		}

		return ResourceHandle<T>(result, resourceName, this);
	}

	template<typename T>
	void ResourceLoader<T>::releaseResource(const FlyweightStringA& resourceName)
	{
		ResourceEntryShard& shard = this->getResourceEntryShard(resourceName);
		shard._mutex.lock();

		ResourceEntryMap::FindResult findResult = shard._resourceEntries.find(resourceName);
		ResourceEntry* entry = nullptr;

		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Attempting to release a resource that was not loaded: %s", resourceName.c_str());
		}
		else
		{
			entry = findResult.value()->get();
		}

		if (entry != nullptr)
			entry->_userCount--;

		shard._mutex.unlock();
	}

	template<typename T>
	void ResourceLoader<T>::update(float deltaTime)
	{
		for (uint32 shardIndex = 0; shardIndex < kShardCount; ++shardIndex)
		{
			ResourceEntryShard& entryShard = _resourceEntryShard[shardIndex];
			ResourceShard<T>& resourceShard = _resourceShards[shardIndex];

			struct ExpiredResourceEntry
			{
				FlyweightStringA	_resourceName;
				T*					_resource = nullptr;
			};

			Vector<ExpiredResourceEntry> expiredResourceEntries;

			for (HashBucket<FlyweightStringA, Ptr<ResourceEntry>>& bucket : entryShard._resourceEntries)
			{
				ResourceEntry* entry = bucket.value().get();
				if (entry->_userCount != 0 || entry->_state == ResourceEntry::State::Loading)
					continue;

				entry->_elapsedTime += deltaTime;
				if (entry->_elapsedTime > 10.f)
				{
					ExpiredResourceEntry expiredEntry;
					expiredEntry._resourceName = bucket.key();
					expiredEntry._resource = static_cast<T*>(entry->_resource);
					expiredResourceEntries.push_back(expiredEntry);
				}
			}

			for (const ExpiredResourceEntry& expiredEntry : expiredResourceEntries)
			{
				if (expiredEntry._resource != nullptr)
					onResourceUnload(expiredEntry._resourceName, expiredEntry._resource);
				resourceShard._resourceMap.remove(expiredEntry._resourceName);
				entryShard._resourceEntries.remove(expiredEntry._resourceName);
			}
		}
	}

	template<typename T>
	ResourceShard<T>& ResourceLoader<T>::getResourceShard(const FlyweightStringA& resourceName)
	{
		return _resourceShards[resourceName.getHash() % kShardCount];
	}
}
