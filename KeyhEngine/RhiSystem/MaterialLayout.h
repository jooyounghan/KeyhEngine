#pragma once
#include "MaterialParameterView.h"

namespace keyh
{
	using MaterialBitFlagViews = HashMap<FlyweightStringA, uint32>;
	using MaterialParameterViews = HashMap<FlyweightStringA, MaterialParameterView>;

	class REFLECTIVE(MaterialLayout)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialLayout)

#ifdef KEYH_DEV
		friend class MaterialDefinition;
#endif

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY()
		MaterialBitFlagViews _materialBitFlagViews;

		KEYH_REFLECT_PROPERTY()
		MaterialParameterViews _materialParameterViews;
	
		KEYH_REFLECT_PROPERTY()
		DynamicDataBuffer<byte> _templateMemoryBlock;

	public:
		inline const DynamicDataBuffer<byte>& getTemplateMemoryBlock() const { return _templateMemoryBlock; }

	public:
		void updateMaterialBitFlag(const FlyweightStringA & bitFlagName, bool value);
		void updateMaterialParameter(const MaterialParameterUpdateDesc& updateDesc);
	};
}

#include "generated/MaterialLayout.reflect_generated.inl"
