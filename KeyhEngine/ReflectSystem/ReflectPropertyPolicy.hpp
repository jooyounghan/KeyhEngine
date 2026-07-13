#include "IReflectObject.h"
#include "JsonElement.h"
#include "Vector.h"
#include "HashSet.h"
#include "HashMap.h"

namespace keyh
{
	namespace reflect_policy_detail
	{
		template<typename T>
		using RemoveCvRef_t = RemoveConstant_t<RemoveReference_t<T>>;

		template<typename T>
		inline constexpr bool AlwaysFalse_v = false;

		template<typename T>
		struct IsPointerType
		{
			static constexpr bool value = false;
		};

		template<typename T>
		struct IsPointerType<T*>
		{
			static constexpr bool value = true;
		};

		template<typename ContainerType, typename Func>
		void forEachOccupiedHashBucket(const ContainerType& container, Func&& func)
		{
			const typename ContainerType::Bucket* buckets = container.buckets();
			for (size_t i = 0; i < container.bucketCount(); ++i)
			{
				const typename ContainerType::Bucket& bucket = buckets[i];
				if (bucket.isEmpty())
					continue;

				func(bucket);
			}
		}

		template<typename T>
		struct ReflectContainerAdapter
		{
			static constexpr bool is_registered = false;
		};

		template<typename ElementType>
		struct ReflectContainerAdapter<Vector<ElementType>>
		{
			using ContainerType = Vector<ElementType>;
			using ElementValueType = ElementType;
			static constexpr bool is_registered = true;

			static bool isEqual(const ContainerType& a, const ContainerType& b)
			{
				if (a.size() != b.size())
					return false;

				for (size_t i = 0; i < a.size(); ++i)
				{
					if (ReflectPropertyPolicy<ElementValueType>::isEqual(a[i], b[i]) == false)
						return false;
				}
				return true;
			}

			static void serializeToJson(IBuffer* buffer, const ContainerType& value)
			{
				constexpr char kArrayBegin = '[';
				constexpr char kArrayEnd = ']';
				constexpr char kDelimiter = ',';

				buffer->writeBytes(&kArrayBegin, 1);
				for (size_t i = 0; i < value.size(); ++i)
				{
					if (i > 0)
						buffer->writeBytes(&kDelimiter, 1);

					ReflectPropertyPolicy<ElementValueType>::serializeToJson(buffer, value[i]);
				}
				buffer->writeBytes(&kArrayEnd, 1);
			}

			static void deserializeFromJson(const JsonElement& json, ContainerType& value)
			{
				value.clear();

				JsonValue jsonValue(json.getContext(json.getIndex()), json.getIndex());
				JsonArray jsonArray = jsonValue.getArrayValue();
				for (JsonValue jsonArrayValue = jsonArray.getFirstValue(); jsonArrayValue.isValid(); jsonArrayValue = jsonArray.getNextValue(jsonArrayValue))
				{
					ElementValueType& newValue = value.emplace_back();
					ReflectPropertyPolicy<ElementValueType>::deserializeFromJson(jsonArrayValue, newValue);
				}
			}

			static void serializeToBinary(IBuffer* buffer, const ContainerType& value)
			{
				for (size_t i = 0; i < value.size(); ++i)
				{
					ReflectPropertyPolicy<ElementValueType>::serializeToBinary(buffer, value[i]);
				}
			}

			static void deserializeFromBinary(const void* data, size_t size, ContainerType& value)
			{
				static_assert(AlwaysFalse_v<ContainerType>,
					"ReflectPropertyPolicy<Vector<T>>::deserializeFromBinary is not implemented. "
					"Binary vector deserialization requires an encoded element count and element boundaries.");
			}
		};

		template<typename KeyType, typename Hasher>
		struct ReflectContainerAdapter<HashSet<KeyType, Hasher>>
		{
			using ContainerType = HashSet<KeyType, Hasher>;
			using ElementValueType = KeyType;
			static constexpr bool is_registered = true;

			static bool isEqual(const ContainerType& a, const ContainerType& b)
			{
				if (a.size() != b.size())
					return false;

				const typename ContainerType::Bucket* buckets = a.buckets();
				for (size_t i = 0; i < a.bucketCount(); ++i)
				{
					const typename ContainerType::Bucket& bucket = buckets[i];
					if (bucket.isEmpty())
						continue;

					if (b.contains(bucket.key()) == false)
						return false;
				}
				return true;
			}

			static void serializeToJson(IBuffer* buffer, const ContainerType& value)
			{
				constexpr char kArrayBegin = '[';
				constexpr char kArrayEnd = ']';
				constexpr char kDelimiter = ',';

				buffer->writeBytes(&kArrayBegin, 1);

				bool isFirst = true;
				forEachOccupiedHashBucket(value, [&](const typename ContainerType::Bucket& bucket)
				{
					if (isFirst == false)
						buffer->writeBytes(&kDelimiter, 1);
					isFirst = false;

					ReflectPropertyPolicy<ElementValueType>::serializeToJson(buffer, bucket.key());
				});

				buffer->writeBytes(&kArrayEnd, 1);
			}

			static void deserializeFromJson(const JsonElement& json, ContainerType& value)
			{
				value.clear();

				JsonValue jsonValue(json.getContext(json.getIndex()), json.getIndex());
				JsonArray jsonArray = jsonValue.getArrayValue();
				for (JsonValue jsonArrayValue = jsonArray.getFirstValue(); jsonArrayValue.isValid(); jsonArrayValue = jsonArray.getNextValue(jsonArrayValue))
				{
					ElementValueType newValue{};
					ReflectPropertyPolicy<ElementValueType>::deserializeFromJson(jsonArrayValue, newValue);
					value.insert(keyh::move(newValue));
				}
			}

			static void serializeToBinary(IBuffer* buffer, const ContainerType& value)
			{
				forEachOccupiedHashBucket(value, [&](const typename ContainerType::Bucket& bucket)
				{
					ReflectPropertyPolicy<ElementValueType>::serializeToBinary(buffer, bucket.key());
				});
			}

			static void deserializeFromBinary(const void* data, size_t size, ContainerType& value)
			{
				static_assert(AlwaysFalse_v<ContainerType>,
					"ReflectPropertyPolicy<HashSet<T>>::deserializeFromBinary is not implemented. "
					"Binary hash-set deserialization requires an encoded element count and element boundaries.");
			}
		};

		template<typename KeyType, typename ValueType, typename Hasher>
		struct ReflectContainerAdapter<HashMap<KeyType, ValueType, Hasher>>
		{
			using ContainerType = HashMap<KeyType, ValueType, Hasher>;
			using KeyValueType = KeyType;
			using MappedValueType = ValueType;
			static constexpr bool is_registered = true;

			static bool isEqual(const ContainerType& a, const ContainerType& b)
			{
				if (a.size() != b.size())
					return false;

				const typename ContainerType::Bucket* buckets = a.buckets();
				for (size_t i = 0; i < a.bucketCount(); ++i)
				{
					const typename ContainerType::Bucket& bucket = buckets[i];
					if (bucket.isEmpty())
						continue;

					typename ContainerType::FindResult findResult = b.find(bucket.key());
					if (findResult.isFound() == false || ReflectPropertyPolicy<MappedValueType>::isEqual(bucket.value(), *findResult.value()) == false)
						return false;
				}
				return true;
			}

			static void serializeToJson(IBuffer* buffer, const ContainerType& value)
			{
				constexpr char kArrayBegin = '[';
				constexpr char kArrayEnd = ']';
				constexpr char kObjectBegin = '{';
				constexpr char kObjectEnd = '}';
				constexpr char kDelimiter = ',';
				constexpr char kValueBegin = ':';
				constexpr char kQuote = '"';
				constexpr char kKeyToken[] = "key";
				constexpr char kValueToken[] = "value";

				buffer->writeBytes(&kArrayBegin, 1);

				bool isFirst = true;
				forEachOccupiedHashBucket(value, [&](const typename ContainerType::Bucket& bucket)
				{
					if (isFirst == false)
						buffer->writeBytes(&kDelimiter, 1);
					isFirst = false;

					buffer->writeBytes(&kObjectBegin, 1);
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(kKeyToken, sizeof(kKeyToken) - 1);
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(&kValueBegin, 1);
					ReflectPropertyPolicy<KeyValueType>::serializeToJson(buffer, bucket.key());
					buffer->writeBytes(&kDelimiter, 1);
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(kValueToken, sizeof(kValueToken) - 1);
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(&kValueBegin, 1);
					ReflectPropertyPolicy<MappedValueType>::serializeToJson(buffer, bucket.value());
					buffer->writeBytes(&kObjectEnd, 1);
				});

				buffer->writeBytes(&kArrayEnd, 1);
			}

			static void deserializeFromJson(const JsonElement& json, ContainerType& value)
			{
				value.clear();

				JsonValue jsonValue(json.getContext(json.getIndex()), json.getIndex());
				JsonArray jsonArray = jsonValue.getArrayValue();
				for (JsonValue jsonArrayValue = jsonArray.getFirstValue(); jsonArrayValue.isValid(); jsonArrayValue = jsonArray.getNextValue(jsonArrayValue))
				{
					KeyValueType newKey{};
					MappedValueType newValue{};
					JsonObject entryObject = jsonArrayValue.getObjectValue();
					for (JsonKey jsonKey = entryObject.getFirstKey(); jsonKey.isValid(); jsonKey = entryObject.getNextKey(jsonKey))
					{
						const StringViewA keyName = jsonKey.getKeyName();
						if (keyName == StringViewA("key"))
						{
							ReflectPropertyPolicy<KeyValueType>::deserializeFromJson(jsonKey.getValue(), newKey);
						}
						else if (keyName == StringViewA("value"))
						{
							ReflectPropertyPolicy<MappedValueType>::deserializeFromJson(jsonKey.getValue(), newValue);
						}
					}

					value.insert(keyh::move(newKey), keyh::move(newValue), true);
				}
			}

			static void serializeToBinary(IBuffer* buffer, const ContainerType& value)
			{
				forEachOccupiedHashBucket(value, [&](const typename ContainerType::Bucket& bucket)
				{
					ReflectPropertyPolicy<KeyValueType>::serializeToBinary(buffer, bucket.key());
					ReflectPropertyPolicy<MappedValueType>::serializeToBinary(buffer, bucket.value());
				});
			}

			static void deserializeFromBinary(const void* data, size_t size, ContainerType& value)
			{
				static_assert(AlwaysFalse_v<ContainerType>,
					"ReflectPropertyPolicy<HashMap<K, V>>::deserializeFromBinary is not implemented. "
					"Binary hash-map deserialization requires an encoded element count and entry boundaries.");
			}
		};

		template<typename T, bool IsReflectObject = IsDerivedFrom_v<T, IReflectObject>, bool IsContainer = ReflectContainerAdapter<T>::is_registered>
		struct ReflectPropertyCorePolicy;

		template<typename T, bool IsPointer = IsPointerType<RemoveCvRef_t<T>>::value>
		struct ReflectPropertyModifierPolicy;

		template<typename T>
		struct ReflectPropertyCorePolicy<T, false, false>
		{
			static bool isEqual(const T& a, const T& b)
			{
				return a == b;
			}

			static void serializeToJson(IBuffer* buffer, const T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T>::serializeToJson is not implemented for this type. "
					"Specialize ReflectPropertyPolicy<T> to add JSON serialization support.");
			}

			static void deserializeFromJson(const JsonElement& json, T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T>::deserializeFromJson is not implemented for this type. "
					"Specialize ReflectPropertyPolicy<T> to add JSON deserialization support.");
			}

			static void serializeToBinary(IBuffer* buffer, const T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T>::serializeToBinary is not implemented for this type. "
					"Specialize ReflectPropertyPolicy<T> to add binary serialization support.");
			}

			static void deserializeFromBinary(const void* data, size_t size, T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T>::deserializeFromBinary is not implemented for this type. "
					"Specialize ReflectPropertyPolicy<T> to add binary deserialization support.");
			}
		};

		template<typename T>
		struct ReflectPropertyCorePolicy<T, true, false>
		{
			static bool isEqual(const T& a, const T& b)
			{
				const Vector<Ptr<IReflectProperty>>& properties = a.getMetaObject().getReflectProperties();
				for (size_t i = 0; i < properties.size(); ++i)
				{
					IReflectProperty* property = properties[i].get();
					if (property == nullptr)
						continue;

					if (property->isEqual(&a, &b) == false)
						return false;
				}
				return true;
			}

			static void serializeToJson(IBuffer* buffer, const T& value)
			{
				constexpr char kObjectBegin = '{';
				constexpr char kObjectEnd = '}';
				constexpr char kDelimiter = ',';
				constexpr char kQuote = '"';
				constexpr char kValueBegin = ':';

				buffer->writeBytes(&kObjectBegin, 1);

				const Vector<Ptr<IReflectProperty>>& properties = value.getMetaObject().getReflectProperties();
				bool isFirst = true;
				for (size_t i = 0; i < properties.size(); ++i)
				{
					IReflectProperty* property = properties[i].get();
					if (property == nullptr)
						continue;

					if (isFirst == false)
						buffer->writeBytes(&kDelimiter, 1);
					isFirst = false;

					const FlyweightStringA& propertyName = property->getPropertyName();
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(propertyName.c_str(), propertyName.size());
					buffer->writeBytes(&kQuote, 1);
					buffer->writeBytes(&kValueBegin, 1);
					property->serializeToJson(buffer, &value);
				}

				buffer->writeBytes(&kObjectEnd, 1);
			}

			static void deserializeFromJson(const JsonElement& json, T& value)
			{
				JsonValue jsonValue(json.getContext(json.getIndex()), json.getIndex());
				JsonObject jsonObject = jsonValue.getObjectValue();
				const Vector<Ptr<IReflectProperty>>& properties = value.getMetaObject().getReflectProperties();
				for (JsonKey jsonKey = jsonObject.getFirstKey(); jsonKey.isValid(); jsonKey = jsonObject.getNextKey(jsonKey))
				{
					const StringViewA keyName = jsonKey.getKeyName();
					for (size_t i = 0; i < properties.size(); ++i)
					{
						IReflectProperty* property = properties[i].get();
						if (property == nullptr || property->getPropertyName().getStringView() != keyName)
							continue;

						property->deserializeFromJson(jsonKey.getValue(), &value);
						break;
					}
				}
			}

			static void serializeToBinary(IBuffer* buffer, const T& value)
			{
				const Vector<Ptr<IReflectProperty>>& properties = value.getMetaObject().getReflectProperties();
				for (size_t i = 0; i < properties.size(); ++i)
				{
					IReflectProperty* property = properties[i].get();
					if (property == nullptr)
						continue;

					property->serializeToBinary(buffer, &value);
				}
			}

			static void deserializeFromBinary(const void* data, size_t size, T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T>::deserializeFromBinary is not implemented for IReflectObject-derived types. "
					"Binary object deserialization requires a structured format with explicit property boundaries.");
			}
		};

		template<typename T>
		struct ReflectPropertyCorePolicy<T, false, true>
		{
			static bool isEqual(const T& a, const T& b)
			{
				return ReflectContainerAdapter<T>::isEqual(a, b);
			}

			static void serializeToJson(IBuffer* buffer, const T& value)
			{
				ReflectContainerAdapter<T>::serializeToJson(buffer, value);
			}

			static void deserializeFromJson(const JsonElement& json, T& value)
			{
				ReflectContainerAdapter<T>::deserializeFromJson(json, value);
			}

			static void serializeToBinary(IBuffer* buffer, const T& value)
			{
				ReflectContainerAdapter<T>::serializeToBinary(buffer, value);
			}

			static void deserializeFromBinary(const void* data, size_t size, T& value)
			{
				ReflectContainerAdapter<T>::deserializeFromBinary(data, size, value);
			}
		};

		template<typename T>
		struct ReflectPropertyModifierPolicy<T, false>
		{
			using CoreType = RemoveCvRef_t<T>;

			static bool isEqual(const T& a, const T& b)
			{
				return ReflectPropertyCorePolicy<CoreType>::isEqual(a, b);
			}

			static void serializeToJson(IBuffer* buffer, const T& value)
			{
				ReflectPropertyCorePolicy<CoreType>::serializeToJson(buffer, value);
			}

			static void deserializeFromJson(const JsonElement& json, T& value)
			{
				ReflectPropertyCorePolicy<CoreType>::deserializeFromJson(json, value);
			}

			static void serializeToBinary(IBuffer* buffer, const T& value)
			{
				ReflectPropertyCorePolicy<CoreType>::serializeToBinary(buffer, value);
			}

			static void deserializeFromBinary(const void* data, size_t size, T& value)
			{
				ReflectPropertyCorePolicy<CoreType>::deserializeFromBinary(data, size, value);
			}
		};

		template<typename T>
		struct ReflectPropertyModifierPolicy<T, true>
		{
			static bool isEqual(const T& a, const T& b)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T*> is not implemented. "
					"Add pointer-specific behavior in ReflectPropertyModifierPolicy to support reflected pointer properties.");
				return false;
			}

			static void serializeToJson(IBuffer* buffer, const T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T*>::serializeToJson is not implemented. "
					"Add pointer-specific behavior in ReflectPropertyModifierPolicy to support reflected pointer properties.");
			}

			static void deserializeFromJson(const JsonElement& json, T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T*>::deserializeFromJson is not implemented. "
					"Add pointer-specific behavior in ReflectPropertyModifierPolicy to support reflected pointer properties.");
			}

			static void serializeToBinary(IBuffer* buffer, const T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T*>::serializeToBinary is not implemented. "
					"Add pointer-specific behavior in ReflectPropertyModifierPolicy to support reflected pointer properties.");
			}

			static void deserializeFromBinary(const void* data, size_t size, T& value)
			{
				static_assert(AlwaysFalse_v<T>,
					"ReflectPropertyPolicy<T*>::deserializeFromBinary is not implemented. "
					"Add pointer-specific behavior in ReflectPropertyModifierPolicy to support reflected pointer properties.");
			}
		};
	}

	template<typename T>
	bool ReflectPropertyPolicy<T>::isEqual(const T& a, const T& b)
	{
		return reflect_policy_detail::ReflectPropertyModifierPolicy<T>::isEqual(a, b);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToJson(IBuffer* buffer, const T& value)
	{
		reflect_policy_detail::ReflectPropertyModifierPolicy<T>::serializeToJson(buffer, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::deserializeFromJson(const JsonElement& json, T& value)
	{
		reflect_policy_detail::ReflectPropertyModifierPolicy<T>::deserializeFromJson(json, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::serializeToBinary(IBuffer* buffer, const T& value)
	{
		reflect_policy_detail::ReflectPropertyModifierPolicy<T>::serializeToBinary(buffer, value);
	}

	template<typename T>
	void ReflectPropertyPolicy<T>::deserializeFromBinary(const void* data, size_t size, T& value)
	{
		reflect_policy_detail::ReflectPropertyModifierPolicy<T>::deserializeFromBinary(data, size, value);
	}

// Declares explicit specializations for a built-in type.
// The definitions live in ReflectPropertyPolicy.cpp.
#define DECLARE_REFLECT_PROPERTY_POLICY(Type)																		\
	template<> void ReflectPropertyPolicy<Type>::serializeToJson(IBuffer* buffer, const Type& value);				\
	template<> void ReflectPropertyPolicy<Type>::deserializeFromJson(const JsonElement& json, Type& value);			\
	template<> void ReflectPropertyPolicy<Type>::serializeToBinary(IBuffer* buffer, const Type& value);				\
	template<> void ReflectPropertyPolicy<Type>::deserializeFromBinary(const void* data, size_t size, Type& value);

	DECLARE_REFLECT_PROPERTY_POLICY(int8)
	DECLARE_REFLECT_PROPERTY_POLICY(int16)
	DECLARE_REFLECT_PROPERTY_POLICY(int32)
	DECLARE_REFLECT_PROPERTY_POLICY(int64)
	DECLARE_REFLECT_PROPERTY_POLICY(uint8)
	DECLARE_REFLECT_PROPERTY_POLICY(uint16)
	DECLARE_REFLECT_PROPERTY_POLICY(uint32)
	DECLARE_REFLECT_PROPERTY_POLICY(uint64)
	DECLARE_REFLECT_PROPERTY_POLICY(float)
	DECLARE_REFLECT_PROPERTY_POLICY(double)
	DECLARE_REFLECT_PROPERTY_POLICY(bool)
	DECLARE_REFLECT_PROPERTY_POLICY(StaticStringA)
	DECLARE_REFLECT_PROPERTY_POLICY(FlyweightStringA)

#undef DECLARE_REFLECT_PROPERTY_POLICY
}
