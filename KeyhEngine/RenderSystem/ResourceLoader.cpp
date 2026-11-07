#include "RenderSystemPch.h"
#include "ResourceLoader.h"

namespace keyh
{
	Vector<StaticStringA> ResourceLoader::createResourceDirectories(const utf8* relativePath)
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

	void ResourceLoader::processImportedReflectObject(const StaticStringA& directoryPath, const FlyweightStringA& reflectObjectName, IReflectObject* reflectObject)
	{
	
	}


	ResourceLoader::ResourceLoader(const utf8* relativePath)
		: BinaryReflectObjectLoader(createResourceDirectories(relativePath))
	{}

	ResourceLoader::~ResourceLoader()
	{}

	ResourceShard& ResourceLoader::getResourceShard(const FlyweightStringA& resourceName)
	{
		const uint32 shardIndex = resourceName.getHash() % kShardCount;
		return _resourceShard[shardIndex];
	}

	bool ResourceLoader::requestResource(
		const FlyweightStringA& resourceName
		, void** resource
	)
	{
		ResourceShard& shard = getResourceShard(resourceName);
        shard._mutex.lock();

        ResourceEntryMap::FindResult findResult = shard._resourceEntries.find(resourceName);
		ResourceEntry* entry = findResult.value();

		bool isInitialLoadRequest = false;
		if (findResult.isFound() == false)
		{
            ResourceEntryMap::InsertResult insertResult = shard._resourceEntries.insert(resourceName, ResourceEntry());
            entry = &insertResult.value();
            isInitialLoadRequest = true;
		}

        entry->_userCount++;
        entry->_elapsedTime = 0.f;

		if (isInitialLoadRequest)
		{
			shard._mutex.unlock();

			//void* loadedResource = loadReflectObject(resourceName);	

			shard._mutex.lock();
			// entry->_resource = loadedResource;
			// entry->_state = loadedResource != nullptr ? ResourceEntry::State::Complete: ResourceEntry::State::Failed;
			// entry->_completed.notifyAll();
		}
		else
		{
			//while (entry->_state == ResourceEntry::State::Loading)
			//	entry->_completed.wait(shard._mutex);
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

	void* ResourceLoader::loadReflectObject(const StaticStringA& resourceName)
	{
		for (const StaticStringA& directoryPath : _reflectObjectDirectories)
		{
			//importReflectObjectFile(resourceName);
		}
	
		return nullptr;
	}

}
