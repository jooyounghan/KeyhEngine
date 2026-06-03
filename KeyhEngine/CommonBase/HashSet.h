#pragma once
#include "HashMap.h"

namespace keyh
{
	template<typename Key, typename Hasher = DefaultHasher<Key>>
	class HashSet
	{
	public:
		static constexpr size_t kDefaultCapacity = 11;

	private:
		static constexpr int32 kEmptyPsl = -1;

		struct Bucket
		{
			alignas(Key) byte	_keyStorage[sizeof(Key)];
			int32				_psl;

			bool isEmpty() const noexcept		{ return _psl < 0; }
			Key& key() noexcept					{ return *reinterpret_cast<Key*>(_keyStorage); }
			const Key& key() const noexcept		{ return *reinterpret_cast<const Key*>(_keyStorage); }
		};

	private:
		Bucket*	_buckets	= nullptr;
		size_t	_capacity	= 0;
		size_t	_size		= 0;
		Hasher	_hasher;

	public:
		HashSet();
		explicit HashSet(size_t initialCapacity);
		~HashSet();

	public:
		REMOVE_COPY(HashSet);

	public:
		HashSet(HashSet&& other) noexcept;
		HashSet& operator=(HashSet&& other) noexcept;

	public:
		size_t size() const noexcept;
		size_t capacity() const noexcept;
		bool isEmpty() const noexcept;

	public:
		bool insert(const Key& key);
		bool insert(Key&& key);
		bool remove(const Key& key);
		bool contains(const Key& key) const noexcept;
		void clear() noexcept;

	private:
		void rehash(size_t newCapacity);
		void insertBucketImpl(Bucket* buckets, size_t capacity, Key key);
		size_t bucketIndex(size_t hashValue, size_t cap) const noexcept;
		bool shouldRehash() const noexcept;
		static Bucket* allocateBuckets(size_t count);
		static void freeBuckets(Bucket* buckets, size_t count) noexcept;
	};
}
#include "HashSet.hpp"