#pragma once
#include "JsonElement.h"
#include "ReflectionUtil.h"
#include "IReflectObject.h"
#include "IReflectProperty.h"

namespace keyh
{
	class IBuffer;

	template<typename T>
	struct ReflectPropertyPolicy;

	// Bridges to ReflectMetaObject without requiring its full definition here.
	// Including "ReflectMetaObject.h" directly would create a circular include:
	// ReflectMetaObject.h -> ReflectProperty.h -> ReflectPropertyPolicy.h -> ReflectPropertySerializer.h -> ReflectMetaObject.h
	// The implementation (in ReflectPropertySerializer.cpp) includes "ReflectMetaObject.h" instead.
	struct ReflectMetaObjectBridge
	{
		static const OwnerVector<IReflectProperty>& getReflectProperties(const IReflectObject* object);
		static const IReflectProperty* findProperty(const IReflectObject* object, const FlyweightStringA& propertyName);
	};

	template<typename T, bool IsReflectObject = IsReflectObject_v<T>>
	struct ReflectPropertySerializer
	{
		friend class ReflectPropertyPolicy<T>;

	protected:
		static bool isEqual(const T& a, const T& b);
		static void serializeToJson(IBuffer* buffer, const T& value);
		static void deserializeFromJson(const JsonValue& json, T& value);
		static void serializeToBinary(IBuffer* buffer, const T& value);
		static void deserializeFromBinary(const void* data, size_t size, T& value);
	};

	template<typename T>
	struct ReflectPropertySerializer<T, true>
	{
		friend class ReflectPropertyPolicy<T>;

	protected:
		static bool isEqual(const T& a, const T& b);
		static void serializeToJson(IBuffer* buffer, const T& value);
		static void deserializeFromJson(const JsonValue& json, T& value);
		static void serializeToBinary(IBuffer* buffer, const T& value);
		static void deserializeFromBinary(const void* data, size_t size, T& value);
	};
}

#include "ReflectPropertySerializer.hpp"
