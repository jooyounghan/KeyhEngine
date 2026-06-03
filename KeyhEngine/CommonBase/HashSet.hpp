namespace keyh
{
	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>::Bucket* HashSet<Key, Hasher>::allocateBuckets(size_t count)
	{
		Bucket* buckets = static_cast<Bucket*>(MemoryUtil::alignedMalloc<false, Bucket>(count));
		KEYH_ASSERT(buckets != nullptr, "HashSet: bucket allocation failed");
		for (size_t i = 0; i < count; ++i)
		{
			buckets[i]._psl = kEmptyPsl;
		}
		return buckets;
	}

	template<typename Key, typename Hasher>
	void HashSet<Key, Hasher>::freeBuckets(Bucket* buckets, size_t count) noexcept
	{
		MemoryUtil::alignedFree<Bucket>(static_cast<void*>(buckets));
	}

	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>::HashSet()
		: _capacity(kDefaultCapacity)
		, _size(0)
	{
		_buckets = allocateBuckets(_capacity);
	}

	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>::HashSet(size_t initialCapacity)
		: _capacity(0)
		, _size(0)
	{
		size_t cap = initialCapacity > 0 ? initialCapacity : kDefaultCapacity;
		_capacity = MathUtil::nextPrime(cap > 1 ? cap - 1 : 1);
		_buckets = allocateBuckets(_capacity);
	}

	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>::~HashSet()
	{
		clear();
		freeBuckets(_buckets, _capacity);
		_buckets = nullptr;
		_capacity = 0;
	}

	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>::HashSet(HashSet&& other) noexcept
		: _buckets(other._buckets)
		, _capacity(other._capacity)
		, _size(other._size)
		, _hasher(std::move(other._hasher))
	{
		other._buckets = nullptr;
		other._capacity = 0;
		other._size = 0;
	}

	template<typename Key, typename Hasher>
	HashSet<Key, Hasher>& HashSet<Key, Hasher>::operator=(HashSet&& other) noexcept
	{
		if (this != &other)
		{
			clear();
			freeBuckets(_buckets, _capacity);

			_buckets = other._buckets;
			_capacity = other._capacity;
			_size = other._size;
			_hasher = std::move(other._hasher);

			other._buckets = nullptr;
			other._capacity = 0;
			other._size = 0;
		}
		return *this;
	}

	template<typename Key, typename Hasher>
	size_t HashSet<Key, Hasher>::size() const noexcept
	{
		return _size;
	}

	template<typename Key, typename Hasher>
	size_t HashSet<Key, Hasher>::capacity() const noexcept
	{
		return _capacity;
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::isEmpty() const noexcept
	{
		return _size == 0;
	}

	template<typename Key, typename Hasher>
	size_t HashSet<Key, Hasher>::bucketIndex(size_t hashValue, size_t cap) const noexcept
	{
		return hashValue % cap;
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::shouldRehash() const noexcept
	{
		return _size * 4 > _capacity * 3;
	}

	template<typename Key, typename Hasher>
	void HashSet<Key, Hasher>::insertBucketImpl(Bucket* buckets, size_t cap, Key key)
	{
		size_t idx = bucketIndex(_hasher(key), cap);
		int32 psl = 0;

		while (true)
		{
			Bucket& slot = buckets[idx];

			if (slot.isEmpty())
			{
				new(slot._keyStorage) Key(std::move(key));
				slot._psl = psl;
				return;
			}

			if (slot._psl < psl)
			{
				Key tempKey = std::move(slot.key());
				int32 tempPsl = slot._psl;

				slot.key().~Key();
				new(slot._keyStorage) Key(std::move(key));
				slot._psl = psl;

				key = std::move(tempKey);
				psl = tempPsl;
			}

			psl++;
			idx = (idx + 1) % cap;
		}
	}

	template<typename Key, typename Hasher>
	void HashSet<Key, Hasher>::rehash(size_t newCapacity)
	{
		Bucket* newBuckets = allocateBuckets(newCapacity);

		for (size_t i = 0; i < _capacity; ++i)
		{
			Bucket& slot = _buckets[i];
			if (!slot.isEmpty())
			{
				insertBucketImpl(newBuckets, newCapacity, std::move(slot.key()));
				slot.key().~Key();
				slot._psl = kEmptyPsl;
			}
		}

		freeBuckets(_buckets, _capacity);
		_buckets = newBuckets;
		_capacity = newCapacity;
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::insert(const Key& key)
	{
		if (contains(key)) return false;
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, key);
		++_size;
		return true;
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::insert(Key&& key)
	{
		if (contains(key)) return false;
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, std::move(key));
		++_size;
		return true;
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::remove(const Key& key)
	{
		size_t idx = bucketIndex(_hasher(key), _capacity);
		int32 psl = 0;

		while (true)
		{
			Bucket& slot = _buckets[idx];

			if (slot.isEmpty() || slot._psl < psl) return false;
			if (slot.key() == key)
			{
				slot.key().~Key();
				slot._psl = kEmptyPsl;

				size_t current = idx;
				size_t next = (current + 1) % _capacity;

				while (!_buckets[next].isEmpty() && _buckets[next]._psl > 0)
				{
					new(_buckets[current]._keyStorage) Key(std::move(_buckets[next].key()));
					_buckets[current]._psl = _buckets[next]._psl - 1;

					_buckets[next].key().~Key();
					_buckets[next]._psl = kEmptyPsl;

					current = next;
					next = (current + 1) % _capacity;
				}

				--_size;
				return true;
			}

			psl++;
			idx = (idx + 1) % _capacity;
		}
	}

	template<typename Key, typename Hasher>
	bool HashSet<Key, Hasher>::contains(const Key& key) const noexcept
	{
		size_t idx = bucketIndex(_hasher(key), _capacity);
		int32 psl = 0;

		while (true)
		{
			const Bucket& slot = _buckets[idx];

			if (slot.isEmpty() || slot._psl < psl) return false;
			if (slot.key() == key) return true;

			psl++;
			idx = (idx + 1) % _capacity;
		}
	}

	template<typename Key, typename Hasher>
	void HashSet<Key, Hasher>::clear() noexcept
	{
		for (size_t i = 0; i < _capacity; ++i)
		{
			Bucket& slot = _buckets[i];
			if (!slot.isEmpty())
			{
				slot.key().~Key();
				slot._psl = kEmptyPsl;
			}
		}
		_size = 0;
	}
}