#include "RhiSystemPch.h"
#include "MaterialParameter.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialParameter)
	KEYH_REFLECT_DEFINE_BODY(MaterialBitFlag)

	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialIntParameter, MaterialParameter)

	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialInt2Parameter, MaterialParameter)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialFloatParameter, MaterialParameter)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialFloat2Parameter, MaterialParameter)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialFloat3Parameter, MaterialParameter)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialFloat4Parameter, MaterialParameter)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(MaterialTexturePathParameter, MaterialParameter)


#define DEFINE_MATERIAL_PARAMETER_FACTORY(Type, ValueType)				\
    Material##Type##Parameter::Material##Type##Parameter(				\
        const FlyweightStringA& name, ValueType value)					\
        : MaterialParameter()											\
    {																	\
        setName(name);													\
        _value = value;													\
    }																	\
    Ptr<MaterialParameter> MaterialParameter::create##Type(				\
        const FlyweightStringA& name, ValueType value)					\
    {																	\
        return makePtr<MaterialParameter, Material##Type##Parameter>(	\
            name, value);												\
    }

	DEFINE_MATERIAL_PARAMETER_FACTORY(Int, int32)
	DEFINE_MATERIAL_PARAMETER_FACTORY(Int2, const int2&)
	DEFINE_MATERIAL_PARAMETER_FACTORY(Float, float)
	DEFINE_MATERIAL_PARAMETER_FACTORY(Float2, const float2&)
	DEFINE_MATERIAL_PARAMETER_FACTORY(Float3, const float3&)
	DEFINE_MATERIAL_PARAMETER_FACTORY(Float4, const float4&)
	DEFINE_MATERIAL_PARAMETER_FACTORY(TexturePath, const StaticStringA&)

#undef DEFINE_MATERIAL_PARAMETER_FACTORY
}
#include "generated/MaterialParameter.reflect_generated.cpp.inl"
