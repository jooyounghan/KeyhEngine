#pragma once
#include "MaterialParameterView.h"

namespace keyh
{
	using MaterialBitFlagViews = HashMap<FlyweightStringA, uint32>;
	using MaterialParameterViews = HashMap<FlyweightStringA, MaterialParameterView>;

	class REFLECTIVE(MaterialData)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialData)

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
		inline const MaterialBitFlagViews& getBitFlagViews() const { return _materialBitFlagViews; }
		inline const MaterialParameterViews& getParameterViews() const { return _materialParameterViews; }
	};
}
#include "generated/MaterialData.reflect_generated.inl"
