#include "ReflectSystemPch.h"
#include "ReflectSerializer.h"
#include "JsonDocument.h"
#include "FileWriter.h"
#include "File.h"

namespace keyh
{
namespace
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

    class BinaryReader
    {
    public:
        BinaryReader(const void* data, size_t size)
            : _data(static_cast<const uint8*>(data)), _size(size) {}

        bool readBytes(const void*& outData, size_t size)
        {
            if (_offset + size > _size)
            {
                KEYH_ASSERT_ARGS(false, "Insufficient binary payload. required=%zu, remaining=%zu", size, _size - _offset);
                return false;
            }

            outData = _data + _offset;
            _offset += size;
            return true;
        }

        template<typename T>
        bool readValue(T& value)
        {
            const void* valueData = nullptr;
            if (!readBytes(valueData, sizeof(T)))
                return false;
            memcpy(&value, valueData, sizeof(T));
            return true;
        }

    private:
        const uint8* _data = nullptr;
        size_t _size = 0;
        size_t _offset = 0;
    };
}

// =========================================================================
// ReflectSerializer shared helpers
// =========================================================================

void ReflectSerializer::serializeObjectToBuffer(IBuffer* buffer, const IReflectObject* reflectObject, size_t depth, bool pretty)
{
    buffer->writeBytes(&ReflectionUtil::kObjectBegin, 1);

    const OwnerVector<IReflectProperty>& properties = reflectObject->getReflectProperties();
    bool isFirst = true;
    for (const IReflectProperty* property : properties)
    {
        if (property == nullptr)
            continue;

        if (pretty)
        {
            if (isFirst)
            {
                const char newline = '\n';
                buffer->writeBytes(&newline, 1);
            }
            else
            {
                buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
                const char newline = '\n';
                buffer->writeBytes(&newline, 1);
            }
        }
        else if (isFirst == false)
        {
            buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
        }

        if (pretty)
        {
            for (size_t indent = 0; indent < depth + 1; ++indent)
            {
                buffer->writeBytes("  ", 2);
            }
        }

        const FlyweightStringA& propertyName = property->getPropertyName();
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
        buffer->writeBytes(propertyName.c_str(), propertyName.size());
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
        buffer->writeBytes(&ReflectionUtil::kValueBegin, 1);
        if (pretty)
            buffer->writeBytes(" ", 1);

        property->serializeToJson(buffer, reflectObject, depth + 1, pretty);
        isFirst = false;
    }

    if (pretty && isFirst == false)
    {
        const char newline = '\n';
        buffer->writeBytes(&newline, 1);
        for (size_t indent = 0; indent < depth; ++indent)
        {
            buffer->writeBytes("  ", 2);
        }
    }

    buffer->writeBytes(&ReflectionUtil::kObjectEnd, 1);
}

void ReflectSerializer::deserializeObjectFromJson(const JsonObject& jsonObject, IReflectObject* reflectObject)
{
    for (JsonKey jsonKey = jsonObject.getFirstKey(); jsonKey.isValid(); jsonKey = jsonObject.getNextKey(jsonKey))
    {
        const StringViewA keyName = jsonKey.getKeyName();
        const IReflectProperty* property = reflectObject->findProperty(keyName);
        if (property == nullptr)
            continue;
        property->deserializeFromJson(jsonKey.getValue(), reflectObject);
    }
}

void ReflectSerializer::serializeObjectToBinaryBuffer(IBuffer* buffer, const IReflectObject* reflectObject)
{
    const OwnerVector<IReflectProperty>& properties = reflectObject->getReflectProperties();
    size_t propertyCount = 0;
    for (const IReflectProperty* property : properties)
    {
        if (property != nullptr)
            ++propertyCount;
    }

    buffer->writeBytes(&propertyCount, sizeof(propertyCount));
    for (const IReflectProperty* property : properties)
    {
        if (property == nullptr)
            continue;

        SizeCounterBuffer counter;
        property->serializeToBinary(&counter, reflectObject);

        const FlyweightStringA& propertyName = property->getPropertyName();
        const size_t propertyNameSize = propertyName.size();
        const size_t propertyPayloadSize = counter.getSizeBytes();

        buffer->writeBytes(&propertyNameSize, sizeof(propertyNameSize));
        buffer->writeBytes(propertyName.c_str(), propertyNameSize);
        buffer->writeBytes(&propertyPayloadSize, sizeof(propertyPayloadSize));
        property->serializeToBinary(buffer, reflectObject);
    }
}

void ReflectSerializer::deserializeObjectFromBinary(const void* data, size_t size, IReflectObject* reflectObject)
{
    BinaryReader reader(data, size);
    size_t propertyCount = 0;
    if (!reader.readValue(propertyCount))
        return;

    for (size_t i = 0; i < propertyCount; ++i)
    {
        size_t propertyNameSize = 0;
        if (!reader.readValue(propertyNameSize))
            return;

        const void* propertyNameData = nullptr;
        if (!reader.readBytes(propertyNameData, propertyNameSize))
            return;

        size_t propertyPayloadSize = 0;
        if (!reader.readValue(propertyPayloadSize))
            return;

        const void* propertyPayload = nullptr;
        if (!reader.readBytes(propertyPayload, propertyPayloadSize))
            return;

        const IReflectProperty* property = reflectObject->findProperty(StringViewA(static_cast<const char*>(propertyNameData), propertyNameSize));
        if (property == nullptr)
            continue;

        property->deserializeFromBinary(propertyPayload, propertyPayloadSize, reflectObject);
    }
}

// =========================================================================
// ReflectSerializer file-level API
// =========================================================================

bool ReflectSerializer::serializeToJson(const StringViewA& filePath, const IReflectObject* reflectObject, bool pretty)
{
    if (reflectObject == nullptr)
    {
        KEYH_ASSERT_ARGS(false, "Reflect object is null.");
        return false;
    }

    FileWriter writer;
    if (!writer.open(filePath.c_str()))
    {
        KEYH_ASSERT_ARGS(false, "Failed to open file for writing: %s", filePath.c_str());
        return false;
    }
    serializeObjectToBuffer(&writer, reflectObject, 0, pretty);
    return writer.flush();
}

void ReflectSerializer::deserializeFromJson(const StringViewA& filePath, IReflectObject* reflectObject)
{
    JsonDocument jsonDocument;
    jsonDocument.loadFromFile(filePath.c_str());
    JsonObject rootObject = jsonDocument.getRootObject();

    if (rootObject.isValid() == false)
    {
        KEYH_ASSERT_ARGS(false, "Failed to load JSON document from file: %s", filePath.c_str());
        return;
    }

    deserializeObjectFromJson(rootObject, reflectObject);
}

bool ReflectSerializer::serializeToBinary(const StringViewA& filePath, const IReflectObject* reflectObject)
{
    if (reflectObject == nullptr)
    {
        KEYH_ASSERT_ARGS(false, "Reflect object is null.");
        return false;
    }

    FileWriter writer;
    if (!writer.open(filePath.c_str()))
    {
        KEYH_ASSERT_ARGS(false, "Failed to open file for writing: %s", filePath.c_str());
        return false;
    }
    serializeObjectToBinaryBuffer(&writer, reflectObject);
    return writer.flush();
}

void ReflectSerializer::deserializeFromBinary(const StringViewA& filePath, IReflectObject* reflectObject)
{
    File file;
    if (!file.load(filePath.c_str()))
    {
        KEYH_ASSERT_ARGS(false, "Failed to load binary file: %s", filePath.c_str());
        return;
    }

    deserializeObjectFromBinary(file.getStringBuffer(), file.getFileSize(), reflectObject);
}

// =========================================================================
// ReflectPropertySerializer explicit specialisations — isEqual
// =========================================================================
#define DEFINE_IS_EQUAL(Type)                                                                                       \
    template<> bool ReflectPropertySerializer<Type>::isEqual(const Type& a, const Type& b) { return a == b; }
    DEFINE_IS_EQUAL(int8)
    DEFINE_IS_EQUAL(int16)
    DEFINE_IS_EQUAL(int32)
    DEFINE_IS_EQUAL(int64)
    DEFINE_IS_EQUAL(uint8)
    DEFINE_IS_EQUAL(uint16)
    DEFINE_IS_EQUAL(uint32)
    DEFINE_IS_EQUAL(uint64)
    DEFINE_IS_EQUAL(float)
    DEFINE_IS_EQUAL(double)
    DEFINE_IS_EQUAL(float2)
    DEFINE_IS_EQUAL(float3)
    DEFINE_IS_EQUAL(float4)
    DEFINE_IS_EQUAL(int2)
    DEFINE_IS_EQUAL(int3)
    DEFINE_IS_EQUAL(int4)
    DEFINE_IS_EQUAL(uint2)
    DEFINE_IS_EQUAL(uint3)
    DEFINE_IS_EQUAL(uint4)
    DEFINE_IS_EQUAL(bool)
    DEFINE_IS_EQUAL(StaticStringA)
    DEFINE_IS_EQUAL(FlyweightStringA)
#undef DEFINE_IS_EQUAL

// =========================================================================
// ReflectPropertySerializer explicit specialisations — serializeToJson
// =========================================================================
#pragma region serializeToJson

#define DEFINE_SERIALIZE_TO_JSON_SIGNED_INT(Type)                                                                \
    template<> void ReflectPropertySerializer<Type>::serializeToJson(IBuffer* buffer, const Type& value, size_t depth, bool pretty) {            \
        (void)depth;                                                                                             \
        (void)pretty;                                                                                            \
        bool isNegative = static_cast<int64>(value) < 0;                                                        \
        uint64 absValue = isNegative ? static_cast<uint64>(-static_cast<int64>(value)) : static_cast<uint64>(value); \
        StrUtil::intToStr(isNegative, absValue, buffer);                                                        \
    }

#define DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT(Type)                                                                \
    template<> void ReflectPropertySerializer<Type>::serializeToJson(IBuffer* buffer, const Type& value, size_t depth, bool pretty) {            \
        (void)depth;                                                                                             \
        (void)pretty;                                                                                            \
        StrUtil::intToStr(false, static_cast<uint64>(value), buffer);                                            \
    }

#define DEFINE_SERIALIZE_TO_JSON_FLOAT(Type)                                                                    \
    template<> void ReflectPropertySerializer<Type>::serializeToJson(IBuffer* buffer, const Type& value, size_t depth, bool pretty) {            \
        (void)depth;                                                                                             \
        (void)pretty;                                                                                            \
        StrUtil::floatToStr(static_cast<double>(value), buffer);                                                \
    }

    DEFINE_SERIALIZE_TO_JSON_SIGNED_INT(int8)
    DEFINE_SERIALIZE_TO_JSON_SIGNED_INT(int16)
    DEFINE_SERIALIZE_TO_JSON_SIGNED_INT(int32)
    DEFINE_SERIALIZE_TO_JSON_SIGNED_INT(int64)
    DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT(uint8)
    DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT(uint16)
    DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT(uint32)
    DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT(uint64)

    DEFINE_SERIALIZE_TO_JSON_FLOAT(float)
    DEFINE_SERIALIZE_TO_JSON_FLOAT(double)

#undef DEFINE_SERIALIZE_TO_JSON_SIGNED_INT
#undef DEFINE_SERIALIZE_TO_JSON_UNSIGNED_INT
#undef DEFINE_SERIALIZE_TO_JSON_FLOAT

    namespace
    {
        template<typename ElementType>
        inline void serializeScalarVectorComponent(IBuffer* buffer, ElementType value)
        {
            if constexpr (IsSame_v<ElementType, float>)
            {
                StrUtil::floatToStr(static_cast<double>(value), buffer);
            }
            else if constexpr (IsSame_v<ElementType, int32>)
            {
                const bool isNegative = static_cast<int64>(value) < 0;
                const uint64 absValue = isNegative
                    ? static_cast<uint64>(-static_cast<int64>(value))
                    : static_cast<uint64>(value);
                StrUtil::intToStr(isNegative, absValue, buffer);
            }
            else
            {
                StrUtil::intToStr(false, static_cast<uint64>(value), buffer);
            }
        }

        template<typename VectorType, typename ElementType, size_t ComponentCount>
        inline void serializeScalarVectorToJson(IBuffer* buffer, const VectorType& value)
        {
            buffer->writeBytes(&ReflectionUtil::kArrayBegin, 1);
            for (size_t i = 0; i < ComponentCount; ++i)
            {
                if (i > 0)
                    buffer->writeBytes(&ReflectionUtil::kDelimiter, 1);
                serializeScalarVectorComponent(buffer, static_cast<ElementType>(value[i]));
            }
            buffer->writeBytes(&ReflectionUtil::kArrayEnd, 1);
        }
    }

#define DEFINE_SERIALIZE_VECTOR_TO_JSON(Type, ElementType, ComponentCount)                                                                \
    template<> void ReflectPropertySerializer<Type>::serializeToJson(IBuffer* buffer, const Type& value, size_t depth, bool pretty) {   \
        (void)depth;                                                                                                                       \
        (void)pretty;                                                                                                                      \
        serializeScalarVectorToJson<Type, ElementType, ComponentCount>(buffer, value);                                                    \
    }

    DEFINE_SERIALIZE_VECTOR_TO_JSON(float2, float, 2)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(float3, float, 3)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(float4, float, 4)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(int2, int32, 2)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(int3, int32, 3)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(int4, int32, 4)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(uint2, uint32, 2)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(uint3, uint32, 3)
    DEFINE_SERIALIZE_VECTOR_TO_JSON(uint4, uint32, 4)

#undef DEFINE_SERIALIZE_VECTOR_TO_JSON

    template<>
    void ReflectPropertySerializer<bool>::serializeToJson(IBuffer* buffer, const bool& value, size_t depth, bool pretty)
    {
        (void)depth;
        (void)pretty;
        constexpr char kTrue[] = "true";
        constexpr char kFalse[] = "false";
        if (value)
            buffer->writeBytes(kTrue, sizeof(kTrue) - 1);
        else
            buffer->writeBytes(kFalse, sizeof(kFalse) - 1);
    }

    template<>
    void ReflectPropertySerializer<StaticStringA>::serializeToJson(IBuffer* buffer, const StaticStringA& value, size_t depth, bool pretty)
    {
        (void)depth;
        (void)pretty;
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
        buffer->writeBytes(value.c_str(), value.size());
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
    }

    template<>
    void ReflectPropertySerializer<FlyweightStringA>::serializeToJson(IBuffer* buffer, const FlyweightStringA& value, size_t depth, bool pretty)
    {
        (void)depth;
        (void)pretty;
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
        buffer->writeBytes(value.c_str(), value.size());
        buffer->writeBytes(&ReflectionUtil::kQuote, 1);
    }

#pragma endregion

// =========================================================================
// ReflectPropertySerializer explicit specialisations — deserializeFromJson
// =========================================================================
#pragma region deserializeFromJson

#define DEFINE_DESERIALIZE_FROM_JSON_INT(Type)                                                          \
    template<> void ReflectPropertySerializer<Type>::deserializeFromJson(const JsonValue& json, Type& value)    \
    {                                                                                                   \
        value = static_cast<Type>(json.getIntValue());                                                   \
    }

#define DEFINE_DESERIALIZE_FROM_JSON_FLOAT(Type)                                                        \
    template<> void ReflectPropertySerializer<Type>::deserializeFromJson(const JsonValue& json, Type& value)    \
    {                                                                                                   \
        value = static_cast<Type>(json.getFloatValue());                                                 \
    }

    DEFINE_DESERIALIZE_FROM_JSON_INT(int8)
    DEFINE_DESERIALIZE_FROM_JSON_INT(int16)
    DEFINE_DESERIALIZE_FROM_JSON_INT(int32)
    DEFINE_DESERIALIZE_FROM_JSON_INT(int64)
    DEFINE_DESERIALIZE_FROM_JSON_INT(uint8)
    DEFINE_DESERIALIZE_FROM_JSON_INT(uint16)
    DEFINE_DESERIALIZE_FROM_JSON_INT(uint32)
    DEFINE_DESERIALIZE_FROM_JSON_INT(uint64)

    DEFINE_DESERIALIZE_FROM_JSON_FLOAT(float)
    DEFINE_DESERIALIZE_FROM_JSON_FLOAT(double)

#undef DEFINE_DESERIALIZE_FROM_JSON_INT
#undef DEFINE_DESERIALIZE_FROM_JSON_FLOAT

    namespace
    {
        template<typename ElementType>
        inline ElementType deserializeScalarVectorComponent(const JsonValue& jsonValue)
        {
            if constexpr (IsSame_v<ElementType, float>)
            {
                return static_cast<ElementType>(jsonValue.getFloatValue());
            }
            else
            {
                return static_cast<ElementType>(jsonValue.getIntValue());
            }
        }

        template<typename VectorType, typename ElementType, size_t ComponentCount>
        inline void deserializeScalarVectorFromJson(const JsonValue& json, VectorType& value)
        {
            JsonArray jsonArray = json.getArrayValue();
            size_t index = 0;
            for (JsonValue jsonValue = jsonArray.getFirstValue(); jsonValue.isValid() && index < ComponentCount; jsonValue = jsonArray.getNextValue(jsonValue), ++index)
            {
                value[index] = deserializeScalarVectorComponent<ElementType>(jsonValue);
            }
        }
    }

#define DEFINE_DESERIALIZE_VECTOR_FROM_JSON(Type, ElementType, ComponentCount)                                               \
    template<> void ReflectPropertySerializer<Type>::deserializeFromJson(const JsonValue& json, Type& value)                \
    {                                                                                                                         \
        deserializeScalarVectorFromJson<Type, ElementType, ComponentCount>(json, value);                                    \
    }

    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(float2, float, 2)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(float3, float, 3)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(float4, float, 4)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(int2, int32, 2)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(int3, int32, 3)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(int4, int32, 4)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(uint2, uint32, 2)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(uint3, uint32, 3)
    DEFINE_DESERIALIZE_VECTOR_FROM_JSON(uint4, uint32, 4)

#undef DEFINE_DESERIALIZE_VECTOR_FROM_JSON

    template<>
    void ReflectPropertySerializer<bool>::deserializeFromJson(const JsonValue& json, bool& value)
    {
        value = json.getBoolValue();
    }

    template<>
    void ReflectPropertySerializer<StaticStringA>::deserializeFromJson(const JsonValue& json, StaticStringA& value)
    {
        StringViewA stringView = json.getStringValue();
        value = StaticStringA(stringView.c_str(), stringView.length());
    }

    template<>
    void ReflectPropertySerializer<FlyweightStringA>::deserializeFromJson(const JsonValue& json, FlyweightStringA& value)
    {
        StringViewA stringView = json.getStringValue();
        value = FlyweightStringA(stringView);
    }

#pragma endregion

// =========================================================================
// ReflectPropertySerializer explicit specialisations — serializeToBinary
// =========================================================================
#pragma region serializeToBinary

#define DEFINE_SERIALIZE_TO_BINARY(Type)                                                                        \
    template<> void ReflectPropertySerializer<Type>::serializeToBinary(IBuffer* buffer, const Type& value) {    \
        buffer->writeBytes(&value, sizeof(value));                                                              \
    }

    DEFINE_SERIALIZE_TO_BINARY(int8)
    DEFINE_SERIALIZE_TO_BINARY(int16)
    DEFINE_SERIALIZE_TO_BINARY(int32)
    DEFINE_SERIALIZE_TO_BINARY(int64)
    DEFINE_SERIALIZE_TO_BINARY(uint8)
    DEFINE_SERIALIZE_TO_BINARY(uint16)
    DEFINE_SERIALIZE_TO_BINARY(uint32)
    DEFINE_SERIALIZE_TO_BINARY(uint64)
    DEFINE_SERIALIZE_TO_BINARY(float)
    DEFINE_SERIALIZE_TO_BINARY(double)
    DEFINE_SERIALIZE_TO_BINARY(float2)
    DEFINE_SERIALIZE_TO_BINARY(float3)
    DEFINE_SERIALIZE_TO_BINARY(float4)
    DEFINE_SERIALIZE_TO_BINARY(int2)
    DEFINE_SERIALIZE_TO_BINARY(int3)
    DEFINE_SERIALIZE_TO_BINARY(int4)
    DEFINE_SERIALIZE_TO_BINARY(uint2)
    DEFINE_SERIALIZE_TO_BINARY(uint3)
    DEFINE_SERIALIZE_TO_BINARY(uint4)
    DEFINE_SERIALIZE_TO_BINARY(bool)
#undef DEFINE_SERIALIZE_TO_BINARY

    template<>
    void ReflectPropertySerializer<StaticStringA>::serializeToBinary(IBuffer* buffer, const StaticStringA& value)
    {
        const size_t stringSize = value.size();
        buffer->writeBytes(&stringSize, sizeof(stringSize));
        buffer->writeBytes(value.c_str(), stringSize);
    }

    template<>
    void ReflectPropertySerializer<FlyweightStringA>::serializeToBinary(IBuffer* buffer, const FlyweightStringA& value)
    {
        const size_t stringSize = value.size();
        buffer->writeBytes(&stringSize, sizeof(stringSize));
        buffer->writeBytes(value.c_str(), stringSize);
    }

#pragma endregion

// =========================================================================
// ReflectPropertySerializer explicit specialisations — deserializeFromBinary
// =========================================================================
#pragma region deserializeFromBinary

#define DEFINE_DESERIALIZE_FROM_BINARY(Type)                                                                                        \
    template<> void ReflectPropertySerializer<Type>::deserializeFromBinary(const void* data, size_t size, Type& value) {             \
        if (size < sizeof(value)) {                                                                                                  \
            KEYH_ASSERT_ARGS(false, "Insufficient binary payload. required=%zu, actual=%zu", sizeof(value), size);                  \
            return;                                                                                                                  \
        }                                                                                                                            \
        memcpy(&value, data, sizeof(value));                                                                                         \
    }

    DEFINE_DESERIALIZE_FROM_BINARY(int8)
    DEFINE_DESERIALIZE_FROM_BINARY(int16)
    DEFINE_DESERIALIZE_FROM_BINARY(int32)
    DEFINE_DESERIALIZE_FROM_BINARY(int64)
    DEFINE_DESERIALIZE_FROM_BINARY(uint8)
    DEFINE_DESERIALIZE_FROM_BINARY(uint16)
    DEFINE_DESERIALIZE_FROM_BINARY(uint32)
    DEFINE_DESERIALIZE_FROM_BINARY(uint64)
    DEFINE_DESERIALIZE_FROM_BINARY(float)
    DEFINE_DESERIALIZE_FROM_BINARY(double)
    DEFINE_DESERIALIZE_FROM_BINARY(float2)
    DEFINE_DESERIALIZE_FROM_BINARY(float3)
    DEFINE_DESERIALIZE_FROM_BINARY(float4)
    DEFINE_DESERIALIZE_FROM_BINARY(int2)
    DEFINE_DESERIALIZE_FROM_BINARY(int3)
    DEFINE_DESERIALIZE_FROM_BINARY(int4)
    DEFINE_DESERIALIZE_FROM_BINARY(uint2)
    DEFINE_DESERIALIZE_FROM_BINARY(uint3)
    DEFINE_DESERIALIZE_FROM_BINARY(uint4)
    DEFINE_DESERIALIZE_FROM_BINARY(bool)
#undef DEFINE_DESERIALIZE_FROM_BINARY

    template<>
    void ReflectPropertySerializer<StaticStringA>::deserializeFromBinary(const void* data, size_t size, StaticStringA& value)
    {
        BinaryReader reader(data, size);
        size_t stringSize = 0;
        if (!reader.readValue(stringSize))
            return;

        const void* stringData = nullptr;
        if (!reader.readBytes(stringData, stringSize))
            return;

        value = StaticStringA(static_cast<const char*>(stringData), stringSize);
    }

    template<>
    void ReflectPropertySerializer<FlyweightStringA>::deserializeFromBinary(const void* data, size_t size, FlyweightStringA& value)
    {
        BinaryReader reader(data, size);
        size_t stringSize = 0;
        if (!reader.readValue(stringSize))
            return;

        const void* stringData = nullptr;
        if (!reader.readBytes(stringData, stringSize))
            return;

        value = FlyweightStringA(StringViewA(static_cast<const char*>(stringData), stringSize));
    }

#pragma endregion

}
