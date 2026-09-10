namespace keyh
{
	namespace ReflectBinaryDetail
	{
		class SizeCounterBuffer : public IBuffer
		{
		public:
			virtual void writeBytes(const void* input, size_t size) override
			{
				(void)input;
				_size += size;
			}

			virtual void resetRaw() override { _size = 0; }
			virtual size_t getSizeBytes() const override { return _size; }
			virtual size_t getCapacityBytes() const override { return kInvalidSizeT; }
			virtual void* getRawBuffer() override { return nullptr; }
			virtual const void* getRawBuffer() const override { return nullptr; }
			virtual size_t getAvailableSizeBytes() const override { return kInvalidSizeT; }

		private:
			size_t _size = 0;
		};

		inline bool readBytes(const void* data, size_t size, size_t& offset, const void*& outData, size_t readSize)
		{
			if (offset + readSize > size)
			{
				KEYH_ASSERT_ARGS(false, "Insufficient binary payload. required=%zu, remaining=%zu", readSize, size - offset);
				return false;
			}

			outData = static_cast<const uint8*>(data) + offset;
			offset += readSize;
			return true;
		}

		inline bool readSize(const void* data, size_t size, size_t& offset, size_t& value)
		{
			const void* valueData = nullptr;
			if (!readBytes(data, size, offset, valueData, sizeof(value)))
				return false;

			memcpy(&value, valueData, sizeof(value));
			return true;
		}

		inline void writeBufferToJson(IBuffer* buffer, const void* data, size_t size)
		{
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes(data, size);
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		}

		template<typename BufferType>
		inline bool isBufferEqual(const BufferType& a, const BufferType& b)
		{
			if (a.getSizeBytes() != b.getSizeBytes())
				return false;
			if (a.getSizeBytes() == 0)
				return true;
			return memcmp(a.getRawBuffer(), b.getRawBuffer(), a.getSizeBytes()) == 0;
		}

		template<typename BufferType>
		inline void serializeBufferToBinary(IBuffer* buffer, const BufferType& value)
		{
			const size_t payloadSize = value.getSizeBytes();
			buffer->writeBytes(&payloadSize, sizeof(payloadSize));
			buffer->writeBytes(value.getRawBuffer(), payloadSize);
		}

		template<typename ValueType>
		inline size_t getBinaryPayloadSize(const ValueType& value)
		{
			SizeCounterBuffer counter;
			ReflectPropertyPolicy<ValueType>::serializeToBinary(&counter, value);
			return counter.getSizeBytes();
		}

		template<typename T, typename BufferType>
		inline void deserializeBufferFromBinary(const void* data, size_t size, BufferType& value)
		{
			size_t offset = 0;
			size_t payloadSize = 0;
			if (!readSize(data, size, offset, payloadSize))
				return;

			if (payloadSize % sizeof(T) != 0)
			{
				KEYH_ASSERT_ARGS(false, "Invalid buffer binary payload size: %zu", payloadSize);
				return;
			}

			const void* payloadData = nullptr;
			if (!readBytes(data, size, offset, payloadData, payloadSize))
				return;

			value.resetRaw();
			value.writeBytes(payloadData, payloadSize);
		}
	}

#pragma region Base
	template<typename T>
	bool ReflectPropertyPolicy<T>::isEqual(const T& a, const T& b)
	{
		return ReflectPropertySerializer<T>::isEqual(a, b);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToJson(IBuffer* buffer, const T& value, size_t depth, bool pretty)
	{
		return ReflectPropertySerializer<T>::serializeToJson(buffer, value, depth, pretty);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::deserializeFromJson(const JsonValue& json, T& value)
	{
		return ReflectPropertySerializer<T>::deserializeFromJson(json, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToBinary(IBuffer* buffer, const T& value)
	{
		return ReflectPropertySerializer<T>::serializeToBinary(buffer, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::deserializeFromBinary(const void* data, size_t size, T& value)
	{
		return ReflectPropertySerializer<T>::deserializeFromBinary(data, size, value);
	}
#pragma endregion

#pragma region Vector Policy
	template<typename ElementType>
	bool ReflectPropertyPolicy<Vector<ElementType>>::isEqual(const Vector<ElementType>& a, const Vector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			if (ReflectPropertyPolicy<ElementType>::isEqual(a[i], b[i]) == false)
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::serializeToJson(IBuffer* buffer, const Vector<ElementType>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}
		for (size_t i = 0; i < value.size(); ++i)
		{
			if (i > 0)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			ReflectPropertyPolicy<ElementType>::serializeToJson(buffer, value[i], depth + 1, pretty);
		}
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}
	
	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::deserializeFromJson(const JsonValue& json, Vector<ElementType>&value)
	{
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid(); jsonValue = jsonArray.getNextValue(jsonValue))
		{
			ElementType& element = value.push_back(ElementType());
			ReflectPropertyPolicy<ElementType>::deserializeFromJson(jsonValue, element);
		}
	}
	
	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::serializeToBinary(IBuffer * buffer, const Vector<ElementType>&value)
	{
		const size_t elementCount = value.size();
		buffer->writeBytes(&elementCount, sizeof(elementCount));

		for (size_t i = 0; i < value.size(); ++i)
		{
			const size_t elementPayloadSize = ReflectBinaryDetail::getBinaryPayloadSize(value[i]);
			buffer->writeBytes(&elementPayloadSize, sizeof(elementPayloadSize));
			ReflectPropertyPolicy<ElementType>::serializeToBinary(buffer, value[i]);
		}
	}
	
	template<typename ElementType>
	void ReflectPropertyPolicy<Vector<ElementType>>::deserializeFromBinary(const void* data, size_t size, Vector<ElementType>&value)
	{
		value.clear();

		size_t offset = 0;
		size_t elementCount = 0;
		if (!ReflectBinaryDetail::readSize(data, size, offset, elementCount))
			return;

		value.reserve(elementCount);
		for (size_t i = 0; i < elementCount; ++i)
		{
			size_t elementPayloadSize = 0;
			if (!ReflectBinaryDetail::readSize(data, size, offset, elementPayloadSize))
				return;

			const void* elementPayload = nullptr;
			if (!ReflectBinaryDetail::readBytes(data, size, offset, elementPayload, elementPayloadSize))
				return;

			ElementType& element = value.push_back(ElementType());
			ReflectPropertyPolicy<ElementType>::deserializeFromBinary(elementPayload, elementPayloadSize, element);
		}
	}
#pragma endregion

#pragma region OwnerVector Policy
	template<typename ElementType>
	bool ReflectPropertyPolicy<OwnerVector<ElementType>>::isEqual(const OwnerVector<ElementType>& a, const OwnerVector<ElementType>& b)
	{
		if (a.size() != b.size())
			return false;

		for (size_t i = 0; i < a.size(); ++i)
		{
			const ElementType* left = a[i];
			const ElementType* right = b[i];
			if (left == nullptr || right == nullptr)
			{
				if (left != right)
					return false;
				continue;
			}

			if (!ReflectPropertyPolicy<ElementType>::isEqual(*left, *right))
				return false;
		}
		return true;
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::serializeToJson(IBuffer* buffer, const OwnerVector<ElementType>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.size() > 0)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}

		for (size_t i = 0; i < value.size(); ++i)
		{
			if (i > 0)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			const ElementType* element = value[i];
			if (element == nullptr)
			{
				buffer->writeBytes(&ReflectionUtil::kQuote, 1);
				buffer->writeBytes("null", 4);
				buffer->writeBytes(&ReflectionUtil::kQuote, 1);
				continue;
			}
			ReflectPropertyPolicy<ElementType>::serializeToJson(buffer, *element, depth + 1, pretty);
		}

		if (pretty && value.size() > 0)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::deserializeFromJson(const JsonValue& json, OwnerVector<ElementType>& value)
	{
		value.clear();

		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid(); jsonValue = jsonArray.getNextValue(jsonValue))
		{
			if (jsonValue.getValueType() == JsonUtil::TapeType::String && jsonValue.getStringValue() == "null")
			{
				value.push_back(Ptr<ElementType>(nullptr));
				continue;
			}

			ElementType* element = value.template emplace_back<ElementType>();
			ReflectPropertyPolicy<ElementType>::deserializeFromJson(jsonValue, *element);
		}
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::serializeToBinary(IBuffer* buffer, const OwnerVector<ElementType>& value)
	{
		(void)buffer;
		(void)value;
		KEYH_ASSERT(false, "OwnerVector binary serialization is not implemented.");
	}

	template<typename ElementType>
	void ReflectPropertyPolicy<OwnerVector<ElementType>>::deserializeFromBinary(const void* data, size_t size, OwnerVector<ElementType>& value)
	{
		(void)data;
		(void)size;
		(void)value;
		KEYH_ASSERT(false, "OwnerVector binary deserialization is not implemented.");
	}
#pragma endregion

#pragma region HashMap Policy
	template<typename KeyType, typename ValueType, typename Hasher>
	bool ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::isEqual(const HashMap<KeyType, ValueType, Hasher>& a, const HashMap<KeyType, ValueType, Hasher>& b)
	{
		if (a.size() != b.size())
			return false;

		for (const auto& bucket : a)
		{
			auto findResult = b.find(bucket.key());
			if (!findResult.isFound())
				return false;

			if (!ReflectPropertyPolicy<ValueType>::isEqual(bucket.value(), *findResult.value()))
				return false;
		}
		return true;
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::serializeToJson(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
		}
		bool isFirst = true;
		for (const auto& bucket : value)
		{
			if (!isFirst)
			{
				buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
				if (pretty)
				{
					const char newline = '\n';
					buffer->writeBytes(&newline, 1);
				}
			}
			isFirst = false;

			if (pretty)
			{
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 2; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes("Key", 3);
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
			if (pretty)
				buffer->writeBytes(" ", 1);
			ReflectPropertyPolicy<KeyType>::serializeToJson(buffer, bucket.key(), depth + 2, pretty);

			buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 2; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}

			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes("Value", 5);
			buffer->writeBytes(&ReflectionUtil::kQuote, 1);
			buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
			if (pretty)
				buffer->writeBytes(" ", 1);
			ReflectPropertyPolicy<ValueType>::serializeToJson(buffer, bucket.value(), depth + 2, pretty);

			if (pretty)
			{
				const char newline = '\n';
				buffer->writeBytes(&newline, 1);
				for (size_t indent = 0; indent < depth + 1; ++indent)
				{
					buffer->writeBytes("  ", 2);
				}
			}
			buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
		}
		if (pretty && value.empty() == false)
		{
			const char newline = '\n';
			buffer->writeBytes(&newline, 1);
			for (size_t indent = 0; indent < depth; ++indent)
			{
				buffer->writeBytes("  ", 2);
			}
		}
		buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::deserializeFromJson(const JsonValue& json, HashMap<KeyType, ValueType, Hasher>& value)
	{
		value.clear();
		JsonArray jsonArray = json.getArrayValue();
		for (JsonValue jsonEntry = jsonArray.getFirstValue(); jsonEntry.isValid(); jsonEntry = jsonArray.getNextValue(jsonEntry))
		{
			JsonObject entryObj = jsonEntry.getObjectValue();
			if (!entryObj.isValid())
				continue;

			KeyType k;
			ValueType v;
			bool hasKey = false;
			bool hasValue = false;
			for (JsonKey jsonKey = entryObj.getFirstKey(); jsonKey.isValid(); jsonKey = entryObj.getNextKey(jsonKey))
			{
				StringViewA keyName = jsonKey.getKeyName();
				if (keyName == "k")
				{
					ReflectPropertyPolicy<KeyType>::deserializeFromJson(jsonKey.getValue(), k);
					hasKey = true;
				}
				else if (keyName == "v")
				{
					ReflectPropertyPolicy<ValueType>::deserializeFromJson(jsonKey.getValue(), v);
					hasValue = true;
				}
			}
			if (hasKey && hasValue)
				value.insert(keyh::move(k), keyh::move(v));
		}
	}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::serializeToBinary(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value)
	{}
	
	template<typename KeyType, typename ValueType, typename Hasher>
	void ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>::deserializeFromBinary(const void* data, size_t size, HashMap<KeyType, ValueType, Hasher>& value)
	{}
#pragma endregion

#pragma region StaticBuffer Policy
	template<typename T, size_t Size>
	bool ReflectPropertyPolicy<StaticBuffer<T, Size>>::isEqual(const StaticBuffer<T, Size>& a, const StaticBuffer<T, Size>& b)
	{
		return ReflectBinaryDetail::isBufferEqual(a, b);
	}

	template<typename T, size_t Size>
	void ReflectPropertyPolicy<StaticBuffer<T, Size>>::serializeToJson(IBuffer* buffer, const StaticBuffer<T, Size>& value, size_t depth, bool pretty)
	{
		(void)depth;
		(void)pretty;
		ReflectBinaryDetail::writeBufferToJson(buffer, value.getRawBuffer(), value.getSizeBytes());
	}

	template<typename T, size_t Size>
	void ReflectPropertyPolicy<StaticBuffer<T, Size>>::deserializeFromJson(const JsonValue& json, StaticBuffer<T, Size>& value)
	{
		StringViewA stringView = json.getStringValue();
		if (stringView.size() >= value.getCapacityBytes())
		{
			KEYH_ASSERT_ARGS(false, "StaticBuffer JSON payload is too large. required=%zu, capacity=%zu", stringView.size(), value.getCapacityBytes());
			return;
		}

		value.resetRaw();
		value.writeBytes(stringView.c_str(), stringView.size());
	}

	template<typename T, size_t Size>
	void ReflectPropertyPolicy<StaticBuffer<T, Size>>::serializeToBinary(IBuffer* buffer, const StaticBuffer<T, Size>& value)
	{
		ReflectBinaryDetail::serializeBufferToBinary(buffer, value);
	}

	template<typename T, size_t Size>
	void ReflectPropertyPolicy<StaticBuffer<T, Size>>::deserializeFromBinary(const void* data, size_t size, StaticBuffer<T, Size>& value)
	{
		size_t offset = 0;
		size_t payloadSize = 0;
		if (!ReflectBinaryDetail::readSize(data, size, offset, payloadSize))
			return;

		if (payloadSize % sizeof(T) != 0)
		{
			KEYH_ASSERT_ARGS(false, "Invalid StaticBuffer binary payload size: %zu", payloadSize);
			return;
		}

		if (payloadSize >= value.getCapacityBytes())
		{
			KEYH_ASSERT_ARGS(false, "StaticBuffer binary payload is too large. required=%zu, capacity=%zu", payloadSize, value.getCapacityBytes());
			return;
		}

		const void* payloadData = nullptr;
		if (!ReflectBinaryDetail::readBytes(data, size, offset, payloadData, payloadSize))
			return;

		value.resetRaw();
		value.writeBytes(payloadData, payloadSize);
	}
#pragma endregion

#pragma region DynamicBuffer Policy
	template<typename T>
	bool ReflectPropertyPolicy<DynamicBuffer<T>>::isEqual(const DynamicBuffer<T>& a, const DynamicBuffer<T>& b)
	{
		return ReflectBinaryDetail::isBufferEqual(a, b);
	}

	template<typename T>
	void ReflectPropertyPolicy<DynamicBuffer<T>>::serializeToJson(IBuffer* buffer, const DynamicBuffer<T>& value, size_t depth, bool pretty)
	{
		(void)depth;
		(void)pretty;
		ReflectBinaryDetail::writeBufferToJson(buffer, value.getRawBuffer(), value.getSizeBytes());
	}

	template<typename T>
	void ReflectPropertyPolicy<DynamicBuffer<T>>::deserializeFromJson(const JsonValue& json, DynamicBuffer<T>& value)
	{
		StringViewA stringView = json.getStringValue();
		if (stringView.size() % sizeof(T) != 0)
		{
			KEYH_ASSERT_ARGS(false, "Invalid DynamicBuffer JSON payload size: %zu", stringView.size());
			return;
		}

		value.resetRaw();
		value.allocate((stringView.size() / sizeof(T)) + 1);
		value.writeBytes(stringView.c_str(), stringView.size());
	}

	template<typename T>
	void ReflectPropertyPolicy<DynamicBuffer<T>>::serializeToBinary(IBuffer* buffer, const DynamicBuffer<T>& value)
	{
		ReflectBinaryDetail::serializeBufferToBinary(buffer, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<DynamicBuffer<T>>::deserializeFromBinary(const void* data, size_t size, DynamicBuffer<T>& value)
	{
		size_t offset = 0;
		size_t payloadSize = 0;
		if (!ReflectBinaryDetail::readSize(data, size, offset, payloadSize))
			return;

		if (payloadSize % sizeof(T) != 0)
		{
			KEYH_ASSERT_ARGS(false, "Invalid DynamicBuffer binary payload size: %zu", payloadSize);
			return;
		}

		const void* payloadData = nullptr;
		if (!ReflectBinaryDetail::readBytes(data, size, offset, payloadData, payloadSize))
			return;

		value.resetRaw();
		value.allocate((payloadSize / sizeof(T)) + 1);
		value.writeBytes(payloadData, payloadSize);
	}
#pragma endregion
}
