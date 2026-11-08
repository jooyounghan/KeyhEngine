#include "ResourceLoader.h"
namespace keyh
{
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
	void ResourceLoader<T>::update(float deltaTime)
	{
		for (uint32 shardIndex = 0; shardIndex < kShardCount; ++shardIndex)
		{
			ResourceEntryShard& entryShard = _resourceEntryShard[shardIndex];
			ResourceShard<T>& resourceShard = _resourceShards[shardIndex];
			Vector<FlyweightStringA> expiredResourceNames;

			for (HashBucket<FlyweightStringA, Ptr<ResourceEntry>>& bucket : entryShard._resourceEntries)
			{
				ResourceEntry* entry = bucket.value().get();
				if (entry->_userCount != 0 || entry->_state == ResourceEntry::State::Loading)
					continue;

				entry->_elapsedTime += deltaTime;
				if (entry->_elapsedTime > 10.f)
					expiredResourceNames.push_back(bucket.key());
			}

			for (const FlyweightStringA& resourceName : expiredResourceNames)
			{
				resourceShard._resourceMap.remove(resourceName);
				entryShard._resourceEntries.remove(resourceName);
			}
		}
	}

	template<typename T>
	ResourceShard<T>& ResourceLoader<T>::getResourceShard(const FlyweightStringA& resourceName)
	{
		return _resourceShards[resourceName.getHash() % kShardCount];
	}
}
