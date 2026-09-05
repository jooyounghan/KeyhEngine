#pragma once
#include "ReflectSerializer.h"
#include "StaticBuffer.h"
#include "DynamicBuffer.h"

namespace keyh
{
	class IBuffer;

#pragma region Base Policy
	template<typename T>
	struct ReflectPropertyPolicy
	{
		static bool isEqual(const T& a, const T& b);
		static void serializeToJson(IBuffer* buffer, const T& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, T& value);
		static void serializeToBinary(IBuffer* buffer, const T& value);
		static void deserializeFromBinary(const void* data, size_t size, T& value);
	};
#pragma endregion

#pragma region Vector Policy
	template<typename ElementType>
	struct ReflectPropertyPolicy<Vector<ElementType>>
	{
		static bool isEqual(const Vector<ElementType>& a, const Vector<ElementType>& b);
		static void serializeToJson(IBuffer* buffer, const Vector<ElementType>& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, Vector<ElementType>& value);
		static void serializeToBinary(IBuffer* buffer, const Vector<ElementType>& value);
		static void deserializeFromBinary(const void* data, size_t size, Vector<ElementType>& value);
	};
#pragma endregion

#pragma region OwnerVector Policy
	template<typename ElementType>
	struct ReflectPropertyPolicy<OwnerVector<ElementType>>
	{
		static bool isEqual(const OwnerVector<ElementType>& a, const OwnerVector<ElementType>& b);
		static void serializeToJson(IBuffer* buffer, const OwnerVector<ElementType>& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, OwnerVector<ElementType>& value);
		static void serializeToBinary(IBuffer* buffer, const OwnerVector<ElementType>& value);
		static void deserializeFromBinary(const void* data, size_t size, OwnerVector<ElementType>& value);
	};
#pragma endregion

#pragma region HashMap Policy
	template<typename KeyType, typename ValueType, typename Hasher>
	struct ReflectPropertyPolicy<HashMap<KeyType, ValueType, Hasher>>
	{
		static bool isEqual(const HashMap<KeyType, ValueType, Hasher>& a, const HashMap<KeyType, ValueType, Hasher>& b);
		static void serializeToJson(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, HashMap<KeyType, ValueType, Hasher>& value);
		static void serializeToBinary(IBuffer* buffer, const HashMap<KeyType, ValueType, Hasher>& value);
		static void deserializeFromBinary(const void* data, size_t size, HashMap<KeyType, ValueType, Hasher>& value);
	};
#pragma endregion

#pragma region StaticBuffer Policy
	template<typename T, size_t Size>
	struct ReflectPropertyPolicy<StaticBuffer<T, Size>>
	{
		static bool isEqual(const StaticBuffer<T, Size>& a, const StaticBuffer<T, Size>& b);
		static void serializeToJson(IBuffer* buffer, const StaticBuffer<T, Size>& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, StaticBuffer<T, Size>& value);
		static void serializeToBinary(IBuffer* buffer, const StaticBuffer<T, Size>& value);
		static void deserializeFromBinary(const void* data, size_t size, StaticBuffer<T, Size>& value);
	};
#pragma endregion

#pragma region DynamicBuffer Policy
	template<typename T>
	struct ReflectPropertyPolicy<DynamicBuffer<T>>
	{
		static bool isEqual(const DynamicBuffer<T>& a, const DynamicBuffer<T>& b);
		static void serializeToJson(IBuffer* buffer, const DynamicBuffer<T>& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, DynamicBuffer<T>& value);
		static void serializeToBinary(IBuffer* buffer, const DynamicBuffer<T>& value);
		static void deserializeFromBinary(const void* data, size_t size, DynamicBuffer<T>& value);
	};
#pragma endregion
}
#include "ReflectPropertyPolicy.hpp"
