#pragma once
#include "TypeCommon.h"
#include "ClassCommon.h"
#include "MathUtil.h"
#include "MemoryUtil.h"
#include "AssertUtil.h"

namespace keyh
{
	template<typename Key>
	struct DefaultHasher
	{
		size_t operator()(const Key& key) const noexcept;
	};

	template<typename Key, typename Value, typename Hasher = DefaultHasher<Key>>
	class HashMap
	{
	public:
		static constexpr size_t kDefaultCapacity = 11;

	private:
		static constexpr int32 kEmptyPsl = -1;

		struct Bucket
		{
			alignas(Key)	byte	_keyStorage[sizeof(Key)];
			alignas(Value)	byte	_valueStorage[sizeof(Value)];
			int32					_psl;

			bool isEmpty() const noexcept			{ return _psl < 0; }
			Key& key() noexcept						{ return *reinterpret_cast<Key*>(_keyStorage); }
			const Key& key() const noexcept			{ return *reinterpret_cast<const Key*>(_keyStorage); }
			Value& value() noexcept					{ return *reinterpret_cast<Value*>(_valueStorage); }
			const Value& value() const noexcept		{ return *reinterpret_cast<const Value*>(_valueStorage); }
		};

	private:
		Bucket*	_buckets	= nullptr;
		size_t	_capacity	= 0;
		size_t	_size		= 0;
		Hasher	_hasher;

	public:
		HashMap();
		explicit HashMap(size_t initialCapacity);
		~HashMap();

	public:
		REMOVE_COPY(HashMap);

	public:
		HashMap(HashMap&& other) noexcept;
		HashMap& operator=(HashMap&& other) noexcept;

	public:
		size_t size() const noexcept;
		size_t capacity() const noexcept;
		bool isEmpty() const noexcept;

	public:
		bool insert(const Key& key, const Value& value);
		bool insert(Key&& key, Value&& value);
		bool insertOrAssign(const Key& key, const Value& value);
		bool insertOrAssign(Key&& key, Value&& value);
		bool remove(const Key& key);
		Value* find(const Key& key) noexcept;
		const Value* find(const Key& key) const noexcept;
		bool contains(const Key& key) const noexcept;
		void clear() noexcept;

	private:
		void rehash(size_t newCapacity);
		void insertBucketImpl(Bucket* buckets, size_t capacity, Key key, Value value);
		size_t bucketIndex(size_t hashValue, size_t cap) const noexcept;
		bool shouldRehash() const noexcept;
		static Bucket* allocateBuckets(size_t count);
		static void freeBuckets(Bucket* buckets, size_t count) noexcept;
	};
}
#include "HashMap.hpp"