namespace keyh
{
	template<typename Key>
	size_t DefaultHasher<Key>::operator()(const Key& key) const noexcept
	{
		const byte* data = reinterpret_cast<const byte*>(MemoryUtil::addressOf(const_cast<Key&>(key)));
		size_t hash = 14695981039346656037ULL;
		for (size_t i = 0; i < sizeof(Key); ++i)
		{
			hash ^= static_cast<size_t>(data[i]);
			hash *= 1099511628211ULL;
		}
		return hash;
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>::Bucket* HashMap<Key, Value, Hasher>::allocateBuckets(size_t count)
	{
		Bucket* buckets = static_cast<Bucket*>(MemoryUtil::alignedMalloc<false, Bucket>(count));
		KEYH_ASSERT(buckets != nullptr, "HashMap: bucket allocation failed");
		for (size_t i = 0; i < count; ++i)
		{
			buckets[i]._psl = kEmptyPsl;
		}
		return buckets;
	}

	template<typename Key, typename Value, typename Hasher>
	void HashMap<Key, Value, Hasher>::freeBuckets(Bucket* buckets, size_t count) noexcept
	{
		MemoryUtil::alignedFree<Bucket>(static_cast<void*>(buckets));
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>::HashMap()
		: _capacity(kDefaultCapacity)
		, _size(0)
	{
		_buckets = allocateBuckets(_capacity);
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>::HashMap(size_t initialCapacity)
		: _capacity(0)
		, _size(0)
	{
		size_t cap = initialCapacity > 0 ? initialCapacity : kDefaultCapacity;
		_capacity = MathUtil::nextPrime(cap > 1 ? cap - 1 : 1);
		_buckets = allocateBuckets(_capacity);
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>::~HashMap()
	{
		clear();
		freeBuckets(_buckets, _capacity);
		_buckets = nullptr;
		_capacity = 0;
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>::HashMap(HashMap&& other) noexcept
		: _buckets(other._buckets)
		, _capacity(other._capacity)
		, _size(other._size)
		, _hasher(std::move(other._hasher))
	{
		other._buckets = nullptr;
		other._capacity = 0;
		other._size = 0;
	}

	template<typename Key, typename Value, typename Hasher>
	HashMap<Key, Value, Hasher>& HashMap<Key, Value, Hasher>::operator=(HashMap&& other) noexcept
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

	template<typename Key, typename Value, typename Hasher>
	size_t HashMap<Key, Value, Hasher>::size() const noexcept
	{
		return _size;
	}

	template<typename Key, typename Value, typename Hasher>
	size_t HashMap<Key, Value, Hasher>::capacity() const noexcept
	{
		return _capacity;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::isEmpty() const noexcept
	{
		return _size == 0;
	}

	template<typename Key, typename Value, typename Hasher>
	size_t HashMap<Key, Value, Hasher>::bucketIndex(size_t hashValue, size_t cap) const noexcept
	{
		return hashValue % cap;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::shouldRehash() const noexcept
	{
		return _size * 4 > _capacity * 3;
	}

	template<typename Key, typename Value, typename Hasher>
	void HashMap<Key, Value, Hasher>::insertBucketImpl(Bucket* buckets, size_t cap, Key key, Value value)
	{
		size_t idx = bucketIndex(_hasher(key), cap);
		int32 psl = 0;

		while (true)
		{
			Bucket& slot = buckets[idx];

			if (slot.isEmpty())
			{
				new(slot._keyStorage) Key(std::move(key));
				new(slot._valueStorage) Value(std::move(value));
				slot._psl = psl;
				return;
			}

			if (slot._psl < psl)
			{
				Key tempKey = std::move(slot.key());
				Value tempValue = std::move(slot.value());
				int32 tempPsl = slot._psl;

				slot.key().~Key();
				slot.value().~Value();
				new(slot._keyStorage) Key(std::move(key));
				new(slot._valueStorage) Value(std::move(value));
				slot._psl = psl;

				key = std::move(tempKey);
				value = std::move(tempValue);
				psl = tempPsl;
			}

			psl++;
			idx = (idx + 1) % cap;
		}
	}

	template<typename Key, typename Value, typename Hasher>
	void HashMap<Key, Value, Hasher>::rehash(size_t newCapacity)
	{
		Bucket* newBuckets = allocateBuckets(newCapacity);

		for (size_t i = 0; i < _capacity; ++i)
		{
			Bucket& slot = _buckets[i];
			if (!slot.isEmpty())
			{
				insertBucketImpl(newBuckets, newCapacity, std::move(slot.key()), std::move(slot.value()));
				slot.key().~Key();
				slot.value().~Value();
				slot._psl = kEmptyPsl;
			}
		}

		freeBuckets(_buckets, _capacity);
		_buckets = newBuckets;
		_capacity = newCapacity;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::insert(const Key& key, const Value& value)
	{
		if (contains(key)) return false;
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, key, value);
		++_size;
		return true;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::insert(Key&& key, Value&& value)
	{
		if (contains(key)) return false;
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, std::move(key), std::move(value));
		++_size;
		return true;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::insertOrAssign(const Key& key, const Value& value)
	{
		Value* existing = find(key);
		if (existing != nullptr)
		{
			*existing = value;
			return false;
		}
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, key, value);
		++_size;
		return true;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::insertOrAssign(Key&& key, Value&& value)
	{
		Value* existing = find(key);
		if (existing != nullptr)
		{
			*existing = std::move(value);
			return false;
		}
		if (shouldRehash()) rehash(MathUtil::nextPrime(_capacity * 2));
		insertBucketImpl(_buckets, _capacity, std::move(key), std::move(value));
		++_size;
		return true;
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::remove(const Key& key)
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
				slot.value().~Value();
				slot._psl = kEmptyPsl;

				size_t current = idx;
				size_t next = (current + 1) % _capacity;

				while (!_buckets[next].isEmpty() && _buckets[next]._psl > 0)
				{
					new(_buckets[current]._keyStorage) Key(std::move(_buckets[next].key()));
					new(_buckets[current]._valueStorage) Value(std::move(_buckets[next].value()));
					_buckets[current]._psl = _buckets[next]._psl - 1;

					_buckets[next].key().~Key();
					_buckets[next].value().~Value();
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

	template<typename Key, typename Value, typename Hasher>
	Value* HashMap<Key, Value, Hasher>::find(const Key& key) noexcept
	{
		size_t idx = bucketIndex(_hasher(key), _capacity);
		int32 psl = 0;

		while (true)
		{
			Bucket& slot = _buckets[idx];

			if (slot.isEmpty() || slot._psl < psl) return nullptr;
			if (slot.key() == key) return &slot.value();

			psl++;
			idx = (idx + 1) % _capacity;
		}
	}

	template<typename Key, typename Value, typename Hasher>
	const Value* HashMap<Key, Value, Hasher>::find(const Key& key) const noexcept
	{
		size_t idx = bucketIndex(_hasher(key), _capacity);
		int32 psl = 0;

		while (true)
		{
			const Bucket& slot = _buckets[idx];

			if (slot.isEmpty() || slot._psl < psl) return nullptr;
			if (slot.key() == key) return &slot.value();

			psl++;
			idx = (idx + 1) % _capacity;
		}
	}

	template<typename Key, typename Value, typename Hasher>
	bool HashMap<Key, Value, Hasher>::contains(const Key& key) const noexcept
	{
		return find(key) != nullptr;
	}

	template<typename Key, typename Value, typename Hasher>
	void HashMap<Key, Value, Hasher>::clear() noexcept
	{
		for (size_t i = 0; i < _capacity; ++i)
		{
			Bucket& slot = _buckets[i];
			if (!slot.isEmpty())
			{
				slot.key().~Key();
				slot.value().~Value();
				slot._psl = kEmptyPsl;
			}
		}
		_size = 0;
	}
}