#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class IMaterialParameterHolder;

	class REFLECTIVE(MaterialBitFlagDefinition)
	{
		friend class MaterialDefinition;
		KEYH_REFLECT_DECLARE_BODY(MaterialBitFlagDefinition)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
			FlyweightStringA _parameterName;
		KEYH_REFLECT_PROPERTY(PropertyName = "BitIndex")
			uint8 _bitIndex;
		KEYH_REFLECT_PROPERTY(PropertyName = "DefaultValue")
			bool _defaultValue;
		KEYH_REFLECT_PROPERTY(PropertyName = "Desc")
			StaticStringA _description;
	};

	class REFLECTIVE(MaterialBitFlagGroupDefinition)
	{
		friend class MaterialDefinition;
		KEYH_REFLECT_DECLARE_BODY(MaterialBitFlagGroupDefinition)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName="BitFlagGroupName")
		StaticStringA _bitFlagGroupName;
		KEYH_REFLECT_PROPERTY(PropertyName = "BitFlags")
		OwnerVector<MaterialBitFlagDefinition> _bitFlags;
	};

	class REFLECTIVE(MaterialParameterDefinition)
	{
		friend class MaterialDefinition;
		KEYH_REFLECT_DECLARE_BODY(MaterialParameterDefinition)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Name")
		FlyweightStringA _parameterName;

		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		MaterialParameterType _parameterType;

		KEYH_REFLECT_PROPERTY(PropertyName = "DefaultValue")
		StaticStringA _defaultValue;

		KEYH_REFLECT_PROPERTY(PropertyName = "Desc")
		StaticStringA _description;

    public:
		inline const FlyweightStringA&		getParameterName() const { return _parameterName; }
		inline uint32						getGpuMemorySize() const { return getParamTypeGpuMemorySize(_parameterType); }
	};
}
#include "generated/MaterialParameterDefinition.reflect_generated.inl"
