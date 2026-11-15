#include "RenderSystemPch.h"
#include "ResourceLoader.h"

namespace keyh
{
	ResourceEntryShard& IResourceLoader::getResourceEntryShard(const FlyweightStringA& resourceName)
	{
		const uint32 shardIndex = resourceName.getHash() % kShardCount;
		return _resourceEntryShard[shardIndex];
	}

	bool IResourceLoader::findOrLoadResource(
		const FlyweightStringA& resourceName
		, void** resource
	)
	{
		ResourceEntryShard& shard = getResourceEntryShard(resourceName);
        shard._mutex.lock();

        ResourceEntryMap::FindResult findResult = shard._resourceEntries.find(resourceName);
		ResourceEntry* entry = nullptr;

		bool isInitialLoadRequest = false;
		if (findResult.isFound() == false)
		{
            ResourceEntryMap::InsertResult insertResult = shard._resourceEntries.insert(
				resourceName, makePtr<ResourceEntry>()
			);
            entry = insertResult.value().get();
            isInitialLoadRequest = true;
		}
		else
		{
			entry = findResult.value()->get();
		}

        entry->_userCount++;
        entry->_elapsedTime = 0.f;

		if (isInitialLoadRequest)
		{
			shard._mutex.unlock();

			void* loadedResource = loadResourceFromFile(resourceName);

			shard._mutex.lock();
			entry->_resource = loadedResource;
			entry->_state = loadedResource != nullptr ? ResourceEntry::State::Complete: ResourceEntry::State::Failed;
			entry->_completed.notifyAll();
		}
		else
		{
			while (entry->_state == ResourceEntry::State::Loading)
				entry->_completed.wait(shard._mutex);
		}

        if (entry->_state == ResourceEntry::State::Failed)
        {
			entry->_userCount--;
			shard._mutex.unlock();
            return false;
        }

		*resource = entry->_resource;
		shard._mutex.unlock();
        return true;
	}
}
