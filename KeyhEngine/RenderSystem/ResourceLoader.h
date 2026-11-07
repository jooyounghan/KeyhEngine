#pragma once

namespace keyh
{
	struct ResourceEntry
	{
		enum class State { Loading, Complete, Failed };

		State				_state = State::Loading;
		uint32				_userCount = 0;
		float				_elapsedTime = 0;
		//ConditionalVariable	_completed;
		void*				_resource = nullptr;
	};

	using ResourceEntryMap = HashMap<FlyweightStringA, ResourceEntry>;
	struct ResourceShard
	{
		Mutex				_mutex;
		ResourceEntryMap	_resourceEntries;
	};

	class ResourceLoader : public BinaryReflectObjectLoader
	{
	public:
		ResourceLoader(const utf8* relativePath);
		virtual ~ResourceLoader() override;

	protected:
		static Vector<StaticStringA> createResourceDirectories(const utf8* relativePath);

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	protected:
		static constexpr uint32 kShardCount = 8;
		ResourceShard _resourceShard[kShardCount];
		ResourceShard& getResourceShard(const FlyweightStringA& resourceName);
		
	protected:
		bool requestResource(
			const FlyweightStringA& resourceName
			, void** resource
		);
		void* loadReflectObject(const StaticStringA& resourceName);

	protected:
		virtual IReflectObject* createReflectObject() = 0;
	};
}

#include "ResourceLoader.hpp"
