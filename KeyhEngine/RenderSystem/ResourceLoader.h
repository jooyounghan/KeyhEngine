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
		template<typename T> friend class ResourceLoader;

	protected:
		IResourceLoader() = default;
		virtual ~IResourceLoader() = default;

	protected:
		static constexpr uint32 kShardCount = 8;
		ResourceEntryShard _resourceEntryShard[kShardCount];
		ResourceEntryShard& getResourceEntryShard(const FlyweightStringA& resourceName);

	private:
		bool findOrLoadResource(
			const FlyweightStringA& resourceName
			, void** resource
		);

	private:
		virtual void* loadResourceFromFile(const FlyweightStringA& resourceName) = 0;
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
	class ResourceLoader;

	template<typename T>
	class ResourceHandle
	{
		friend class ResourceLoader<T>;

	private:
		explicit ResourceHandle(
			T* resource
			, const FlyweightStringA& resourceName
			, ResourceLoader<T>* resourceLoader
		);

	public:
		~ResourceHandle();

	public:
		ResourceHandle(const ResourceHandle<T>& other) = delete;
		ResourceHandle<T>& operator=(const ResourceHandle<T>& other) = delete;

	public:
		ResourceHandle(ResourceHandle<T>&& other) noexcept;
		ResourceHandle<T>& operator=(ResourceHandle<T>&& other) noexcept;

	public:
		inline T* get() const { return _resource; }
		inline bool isValid() const { return _resource != nullptr && _resourceLoader != nullptr; }

	private:
		T*					_resource = nullptr;
		FlyweightStringA	_resourceName;
		ResourceLoader<T>*	_resourceLoader = nullptr;
	};

	template<typename T>
	class ResourceLoader : public IResourceLoader
	{
		friend class ResourceHandle<T>;

	public:
		ResourceLoader(const utf8* fileExtension);
		~ResourceLoader() override = default;

	protected:
		static Vector<StaticStringA> createResourceDirectories(const utf8* relativePath);

	public:
		ResourceHandle<T> requestResource(const FlyweightStringA& resourceName);
		void update(float deltaTime);

	private:
		void releaseResource(const FlyweightStringA& resourceName);

	protected:
		virtual void onResourceLoad(
			const FlyweightStringA& resourceName
			, T* resource
		) = 0;
		virtual void onResourceUnload(
			const FlyweightStringA& resourceName
			, T* resource
		) = 0;


	protected:
		StaticStringA	_fileExtension;

	protected:
		ResourceShard<T>		_resourceShards[kShardCount];
		ResourceShard<T>&		getResourceShard(const FlyweightStringA& resourceName);
	};
}

#include "ResourceLoader.hpp"
