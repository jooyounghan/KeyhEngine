#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class REFLECTIVE(MaterialParameter)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialParameter)
		friend class Material;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _name;
		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		MaterialParameterType _type = MaterialParameterType::Unknown;
		KEYH_REFLECT_PROPERTY(PropertyName = "IntValues")
		Vector<int32> _intValues;
		KEYH_REFLECT_PROPERTY(PropertyName = "FloatValues")
		Vector<float> _floatValues;
		KEYH_REFLECT_PROPERTY(PropertyName = "StringValues")
		StaticStringA _stringValues;

	public:
		inline const FlyweightStringA& getName() const { return _name; }
		inline MaterialParameterType getType() const { return _type; }

	public:
		bool		isValid() const;
		const void*	getData() const;
	};

	class REFLECTIVE(MaterialBitFlag)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialBitFlag)
		friend class Material;

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _name;
		KEYH_REFLECT_PROPERTY(PropertyName = "Value")
		bool _value = false;
	};

	template<>
	struct ReflectPropertySerializer<MaterialParameter>
	{
		friend struct ReflectPropertyPolicy<MaterialParameter>;
	protected:
		static bool isEqual(const MaterialParameter& a, const MaterialParameter& b);
		static void serializeToJson(IBuffer* buffer, const MaterialParameter& value, size_t depth = 0, bool pretty = false);
		static void deserializeFromJson(const JsonValue& json, MaterialParameter& value);
		static void serializeToBinary(IBuffer* buffer, const MaterialParameter& value);
		static size_t deserializeFromBinary(const void* data, size_t size, MaterialParameter& value);
	};
}
#include "generated/MaterialParameter.reflect_generated.inl"