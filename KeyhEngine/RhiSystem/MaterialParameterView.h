#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class REFLECTIVE(MaterialParameterView)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialParameterView)

#ifdef KEYH_DEV
			friend class MaterialDefinition;
#endif

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Type")
		MaterialParameterType _parameterType;

		KEYH_REFLECT_PROPERTY(PropertyName = "Offset")
		uint32 _offset;

	public:
		inline MaterialParameterType	getParameterType() const { return _parameterType; }
		inline uint32					getOffset() const { return _offset; }
	};
}

#include "generated/MaterialParameterView.reflect_generated.inl"
