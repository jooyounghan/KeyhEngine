#include "RhiSystemPch.h"
#include "MaterialParameter.h"
#include "IBuffer.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialParameter)
	KEYH_REFLECT_DEFINE_BODY(MaterialBitFlag)

	bool MaterialParameter::isValid() const
	{
		switch (_type)
		{
		case MaterialParameterType::Int: return _intValues.size() == 1 && _floatValues.empty();
		case MaterialParameterType::Int2: return _intValues.size() == 2 && _floatValues.empty();
		case MaterialParameterType::Float: return _floatValues.size() == 1 && _intValues.empty();
		case MaterialParameterType::Float2: return _floatValues.size() == 2 && _intValues.empty();
		case MaterialParameterType::Float3: return _floatValues.size() == 3 && _intValues.empty();
		case MaterialParameterType::Float4: return _floatValues.size() == 4 && _intValues.empty();
		case MaterialParameterType::ReferencedPath_Texture: return _stringValues.empty() == false && _intValues.empty() && _floatValues.empty();
		default: return false;
		}
	}

	const void* MaterialParameter::getData() const
	{
		if (_type == MaterialParameterType::Int || _type == MaterialParameterType::Int2)
		{
			return static_cast<const void*>(_intValues.data());
		}
		else if (_type == MaterialParameterType::Float || _type == MaterialParameterType::Float2
			|| _type == MaterialParameterType::Float3 || _type == MaterialParameterType::Float4)
		{
			return static_cast<const void*>(_floatValues.data());
		}
		else if (_type == MaterialParameterType::ReferencedPath_Texture)
		{
			return static_cast<const void*>(_stringValues.c_str());
		}
		else
		{
			return nullptr;
		}
	}

	bool ReflectPropertySerializer<MaterialParameter>::isEqual(const MaterialParameter& a, const MaterialParameter& b)
	{
		return a._name == b._name 
			&& a._type == b._type
			&& ReflectPropertyPolicy<Vector<int32>>::isEqual(a._intValues, b._intValues)
			&& ReflectPropertyPolicy<Vector<float>>::isEqual(a._floatValues, b._floatValues)
			&& ReflectPropertyPolicy<StaticStringA>::isEqual(a._stringValues, b._stringValues);
	}

	void ReflectPropertySerializer<MaterialParameter>::serializeToJson(IBuffer* buffer, const MaterialParameter& value, size_t depth, bool pretty)
	{
		buffer->writeBytes("{\"Name\":", 8);
		ReflectPropertyPolicy<FlyweightStringA>::serializeToJson(buffer, value._name, depth + 1, pretty);
		buffer->writeBytes(",\"Type\":", 8);
		ReflectPropertyPolicy<MaterialParameterType>::serializeToJson(buffer, value._type, depth + 1, pretty);
		buffer->writeBytes(",\"Value\":", 9);
		if (value._type == MaterialParameterType::Int || value._type == MaterialParameterType::Int2)
			ReflectPropertyPolicy<Vector<int32>>::serializeToJson(buffer, value._intValues, depth + 1, pretty);
		else
			ReflectPropertyPolicy<Vector<float>>::serializeToJson(buffer, value._floatValues, depth + 1, pretty);
		buffer->writeBytes("}", 1);
	}

	void ReflectPropertySerializer<MaterialParameter>::deserializeFromJson(const JsonValue& json, MaterialParameter& value)
	{
		MaterialParameter result;
		if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
			return;
		const JsonObject object = json.getObjectValue();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() == "Name" && key.getValue().getValueType() == JsonUtil::TapeType::String)
				ReflectPropertyPolicy<FlyweightStringA>::deserializeFromJson(key.getValue(), result._name);
			else if (key.getKeyName() == "Type")
			{
				if (key.getValue().getValueType() == JsonUtil::TapeType::String)
					ReflectEnumTraits<MaterialParameterType>::fromString(key.getValue().getStringValue(), result._type);
				else if (key.getValue().getValueType() == JsonUtil::TapeType::Integer)
				{
					const int type = key.getValue().getIntValue();
					if (type >= 0 && type <= static_cast<int>(MaterialParameterType::ReferencedPath_Texture))
						result._type = static_cast<MaterialParameterType>(type);
				}
			}
		}
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() != "Value" || key.getValue().getValueType() != JsonUtil::TapeType::ArrayStart)
				continue;
			const bool isInteger = result._type == MaterialParameterType::Int || result._type == MaterialParameterType::Int2;
			const JsonArray components = key.getValue().getArrayValue();
			bool valid = true;
			size_t count = 0;
			for (JsonValue component = components.getFirstValue(); component.isValid(); component = components.getNextValue(component))
			{
				++count;
				const JsonUtil::TapeType type = component.getValueType();
				if (count > 4 || (type != JsonUtil::TapeType::Integer && (isInteger || type != JsonUtil::TapeType::Float)))
				{
					valid = false;
					break;
				}
			}
			if (valid == false)
				continue;
			if (isInteger)
				ReflectPropertyPolicy<Vector<int32>>::deserializeFromJson(key.getValue(), result._intValues);
			else
				ReflectPropertyPolicy<Vector<float>>::deserializeFromJson(key.getValue(), result._floatValues);
		}
		value = keyh::move(result);
	}

	void ReflectPropertySerializer<MaterialParameter>::serializeToBinary(IBuffer* buffer, const MaterialParameter& value)
	{
		ReflectPropertyPolicy<FlyweightStringA>::serializeToBinary(buffer, value._name);
		ReflectPropertyPolicy<MaterialParameterType>::serializeToBinary(buffer, value._type);
		ReflectPropertyPolicy<Vector<int32>>::serializeToBinary(buffer, value._intValues);
		ReflectPropertyPolicy<Vector<float>>::serializeToBinary(buffer, value._floatValues);
	}

	size_t ReflectPropertySerializer<MaterialParameter>::deserializeFromBinary(const void* data, size_t size, MaterialParameter& value)
	{
		if (data == nullptr)
			return kInvalidSizeT;
		MaterialParameter result;
		size_t offset = 0;
		size_t consumed = 0;
#define READ_MATERIAL_FIELD(Type, Field) \
		consumed = ReflectPropertyPolicy<Type>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result.Field); \
		if (consumed == kInvalidSizeT || consumed > size - offset) return kInvalidSizeT; \
		offset += consumed;
		READ_MATERIAL_FIELD(FlyweightStringA, _name)
		READ_MATERIAL_FIELD(MaterialParameterType, _type)
		READ_MATERIAL_FIELD(Vector<int32>, _intValues)
		READ_MATERIAL_FIELD(Vector<float>, _floatValues)
#undef READ_MATERIAL_FIELD
		value = keyh::move(result);
		return offset;
	}
}
#include "generated/MaterialParameter.reflect_generated.cpp.inl"