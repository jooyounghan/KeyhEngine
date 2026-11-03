#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class MaterialBitFlagGroupDefinition;
	class MaterialParameterDefinition;
	class MaterialData;

	struct MaterialBitFlagViewDesc
	{
		FlyweightStringA	_materialBitFlagName;
		uint32				_bitOffset;
	};

	struct MaterialParameterViewDesc
	{
		FlyweightStringA		_materialParameterName;
		MaterialParameterType	_parameterType;	
		uint32					_offset;
		uint32					_size;
	};

	class REFLECTIVE(MaterialDefinition)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialDefinition)

	public:
		~MaterialDefinition();

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialName")
		FlyweightStringA _materialName;

		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialBitFlagDefinitions")
		OwnerVector<MaterialBitFlagGroupDefinition> _materialBitFlagDefinitions;

		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialParameterDefinitions")
		OwnerVector<MaterialParameterDefinition> _materialParameterDefinitions;

	private:
		Vector<MaterialBitFlagViewDesc>		_materialBitFlagViewDescs;
		Vector<MaterialParameterViewDesc>	_materialParameterViewDescs;
		DynamicDataBuffer<byte>				_templateMemoryBlock;

	public:
		inline const Vector<MaterialBitFlagViewDesc>&		getMaterialBitFlagViewDescs() const { return _materialBitFlagViewDescs; }
		inline const Vector< MaterialParameterViewDesc>&	getMaterialParameterViewDescs() const { return _materialParameterViewDescs; }

	public:
		virtual void postDeserialize() override;

	private:
		void deserializeMaterialParameterValue(const MaterialParameterDefinition* materialParameterDef, byte* dest);
	};
}

#include "generated/MaterialDefinition.reflect_generated.inl"
