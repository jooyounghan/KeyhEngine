#include "RenderSystemPch.h"
#include "MeshData.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MeshData);

	MeshData::~MeshData()
	{
	}

	void MeshDataBuilder::setMaterial(Ptr<Material> material)
	{
		_meshData._material = keyh::move(material);
	}

	MeshData MeshDataBuilder::build()
	{
		return keyh::move(_meshData);
	}
}

namespace keyh
{
	bool ReflectPropertySerializer<Vertex>::isEqual(const Vertex& a, const Vertex& b)
	{
		return ReflectPropertySerializer<half4>::isEqual(a._position, b._position)
			&& ReflectPropertySerializer<half4>::isEqual(a._normal, b._normal)
			&& ReflectPropertySerializer<half4>::isEqual(a._tangent, b._tangent);
	}

	void ReflectPropertySerializer<Vertex>::serializeToJson(IBuffer* buffer, const Vertex& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_position", sizeof("_position") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half4>::serializeToJson(buffer, value._position, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_normal", sizeof("_normal") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half4>::serializeToJson(buffer, value._normal, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_tangent", sizeof("_tangent") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half4>::serializeToJson(buffer, value._tangent, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
	}

	void ReflectPropertySerializer<Vertex>::deserializeFromJson(const JsonValue& json, Vertex& value)
	{
		if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
			return;
		const JsonObject object = json.getObjectValue();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() == "_position")
				ReflectPropertySerializer<half4>::deserializeFromJson(key.getValue(), value._position);
			else if (key.getKeyName() == "_normal")
				ReflectPropertySerializer<half4>::deserializeFromJson(key.getValue(), value._normal);
			else if (key.getKeyName() == "_tangent")
				ReflectPropertySerializer<half4>::deserializeFromJson(key.getValue(), value._tangent);
		}
	}

	void ReflectPropertySerializer<Vertex>::serializeToBinary(IBuffer* buffer, const Vertex& value)
	{
		ReflectPropertySerializer<half4>::serializeToBinary(buffer, value._position);
		ReflectPropertySerializer<half4>::serializeToBinary(buffer, value._normal);
		ReflectPropertySerializer<half4>::serializeToBinary(buffer, value._tangent);
	}

	size_t ReflectPropertySerializer<Vertex>::deserializeFromBinary(const void* data, size_t size, Vertex& value)
	{
		if (data == nullptr)
			return kInvalidSizeT;

		Vertex result;
		size_t offset = 0;
		size_t consumed = 0;
		consumed = ReflectPropertySerializer<half4>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._position);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		consumed = ReflectPropertySerializer<half4>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._normal);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		consumed = ReflectPropertySerializer<half4>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._tangent);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		value = result;
		return offset;
	}

	bool ReflectPropertySerializer<TextureCoordinate>::isEqual(const TextureCoordinate& a, const TextureCoordinate& b)
	{
		return ReflectPropertySerializer<half2>::isEqual(a._uv, b._uv);
	}

	void ReflectPropertySerializer<TextureCoordinate>::serializeToJson(IBuffer* buffer, const TextureCoordinate& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_uv", sizeof("_uv") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half2>::serializeToJson(buffer, value._uv, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
	}

	void ReflectPropertySerializer<TextureCoordinate>::deserializeFromJson(const JsonValue& json, TextureCoordinate& value)
	{
		if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
			return;
		const JsonObject object = json.getObjectValue();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() == "_uv")
				ReflectPropertySerializer<half2>::deserializeFromJson(key.getValue(), value._uv);
		}
	}

	void ReflectPropertySerializer<TextureCoordinate>::serializeToBinary(IBuffer* buffer, const TextureCoordinate& value)
	{
		ReflectPropertySerializer<half2>::serializeToBinary(buffer, value._uv);
	}

	size_t ReflectPropertySerializer<TextureCoordinate>::deserializeFromBinary(const void* data, size_t size, TextureCoordinate& value)
	{
		if (data == nullptr)
			return kInvalidSizeT;
		TextureCoordinate result;
		size_t offset = 0;
		size_t consumed = 0;
		consumed = ReflectPropertySerializer<half2>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._uv);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		value = result;
		return offset;
	}

	bool ReflectPropertySerializer<VertexColor>::isEqual(const VertexColor& a, const VertexColor& b)
	{
		return ReflectPropertySerializer<half4>::isEqual(a._color, b._color);
	}

	void ReflectPropertySerializer<VertexColor>::serializeToJson(IBuffer* buffer, const VertexColor& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_color", sizeof("_color") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half4>::serializeToJson(buffer, value._color, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
	}

	void ReflectPropertySerializer<VertexColor>::deserializeFromJson(const JsonValue& json, VertexColor& value)
	{
		if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
			return;
		const JsonObject object = json.getObjectValue();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() == "_color")
				ReflectPropertySerializer<half4>::deserializeFromJson(key.getValue(), value._color);
		}
	}

	void ReflectPropertySerializer<VertexColor>::serializeToBinary(IBuffer* buffer, const VertexColor& value)
	{
		ReflectPropertySerializer<half4>::serializeToBinary(buffer, value._color);
	}

	size_t ReflectPropertySerializer<VertexColor>::deserializeFromBinary(const void* data, size_t size, VertexColor& value)
	{
		if (data == nullptr)
			return kInvalidSizeT;
		VertexColor result;
		size_t offset = 0;
		size_t consumed = 0;
		consumed = ReflectPropertySerializer<half4>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._color);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		value = result;
		return offset;
	}

	bool ReflectPropertySerializer<BoneWeight>::isEqual(const BoneWeight& a, const BoneWeight& b)
	{
		return ReflectPropertySerializer<uint16>::isEqual(a._boneIndex, b._boneIndex)
			&& ReflectPropertySerializer<half>::isEqual(a._weight, b._weight);
	}

	void ReflectPropertySerializer<BoneWeight>::serializeToJson(IBuffer* buffer, const BoneWeight& value, size_t depth, bool pretty)
	{
		buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_boneIndex", sizeof("_boneIndex") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<uint16>::serializeToJson(buffer, value._boneIndex, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes("_weight", sizeof("_weight") - 1);
		buffer->writeBytes(&ReflectionUtil::kQuote, 1);
		buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
		ReflectPropertySerializer<half>::serializeToJson(buffer, value._weight, depth + 1, pretty);
		buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
	}

	void ReflectPropertySerializer<BoneWeight>::deserializeFromJson(const JsonValue& json, BoneWeight& value)
	{
		if (json.getValueType() != JsonUtil::TapeType::ObjectStart)
			return;
		const JsonObject object = json.getObjectValue();
		for (JsonKey key = object.getFirstKey(); key.isValid(); key = object.getNextKey(key))
		{
			if (key.getKeyName() == "_boneIndex")
				ReflectPropertySerializer<uint16>::deserializeFromJson(key.getValue(), value._boneIndex);
			else if (key.getKeyName() == "_weight")
				ReflectPropertySerializer<half>::deserializeFromJson(key.getValue(), value._weight);
		}
	}

	void ReflectPropertySerializer<BoneWeight>::serializeToBinary(IBuffer* buffer, const BoneWeight& value)
	{
		ReflectPropertySerializer<uint16>::serializeToBinary(buffer, value._boneIndex);
		ReflectPropertySerializer<half>::serializeToBinary(buffer, value._weight);
	}

	size_t ReflectPropertySerializer<BoneWeight>::deserializeFromBinary(const void* data, size_t size, BoneWeight& value)
	{
		if (data == nullptr)
			return kInvalidSizeT;

		BoneWeight result;
		size_t offset = 0;
		size_t consumed = 0;
		consumed = ReflectPropertySerializer<uint16>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._boneIndex);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		consumed = ReflectPropertySerializer<half>::deserializeFromBinary(static_cast<const byte*>(data) + offset, size - offset, result._weight);
		if (consumed == kInvalidSizeT || consumed > size - offset)
			return kInvalidSizeT;
		offset += consumed;
		value = result;
		return offset;
	}
}
#include "generated/MeshData.reflect_generated.cpp.inl"
