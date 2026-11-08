#pragma once

namespace keyh
{
	struct ResourceEntry
	{
		enum class State { Loading, Complete, Failed };

		State				_state = State::Loading;
		uint32				_userCount = 0;
		float				_elapsedTime = 0;
		ConditionalVariable	_completed;
		void*				_resource = nullptr;
	};

	using ResourceEntryMap = HashMap<FlyweightStringA, Ptr<ResourceEntry>>;
	struct ResourceEntryShard
	{
		Mutex				_mutex;
		ResourceEntryMap	_resourceEntries;
	};

	class IResourceLoader
	{
	protected:
		IResourceLoader() = default;
		virtual ~IResourceLoader() = default;

	protected:
		static constexpr uint32 kShardCount = 8;
		ResourceEntryShard _resourceEntryShard[kShardCount];
		ResourceEntryShard& getResourceEntryShard(const FlyweightStringA& resourceName);

	protected:
		bool requestResource(
			const FlyweightStringA& resourceName
			, void** resource
		);

	protected:
		virtual void* loadResource(const FlyweightStringA& resourceName) = 0;
	};

	template<typename T>
	using ResourceMap = HashMap<FlyweightStringA, Ptr<T>>;

	template<typename T>
	struct ResourceShard
	{
		// share ResourceEntryShard's mutex to protect access to _resourceMap
		// Mutex	_mutex;
		ResourceMap<T>	_resourceMap;
		T*				_currentResource = nullptr;
	};

	template<typename T>
	class ResourceLoader : public IResourceLoader
	{
	public:
		ResourceLoader(const utf8* fileExtension);
		~ResourceLoader() override = default;

	protected:
		static Vector<StaticStringA> createResourceDirectories(const utf8* relativePath);

	public:
		void update(float deltaTime);

	protected:
		StaticStringA	_fileExtension;

	protected:
		ResourceShard<T>		_resourceShards[kShardCount];
		ResourceShard<T>&		getResourceShard(const FlyweightStringA& resourceName);
	};
}

#include "ResourceLoader.hpp"
