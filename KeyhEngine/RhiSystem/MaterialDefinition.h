#pragma once
#include "MaterialEnum.h"

namespace keyh
{
	class MaterialBitFlagGroupDefinition;
	class MaterialParameterDefinition;
	class MaterialLayout;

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

#ifdef KEYH_DEV
			friend class MaterialManager;
#endif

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
		DynamicDataBuffer<byte>				_gpuDefaultMemoryBlock;

	public:
		inline const Vector<MaterialBitFlagViewDesc>&		getMaterialBitFlagViewDescs() const { return _materialBitFlagViewDescs; }
		inline const Vector< MaterialParameterViewDesc>&	getMaterialParameterViewDescs() const { return _materialParameterViewDescs; }

	public:
		void initialize();
		void initializeMaterialLayout(MaterialLayout* materialLayout) const;
	};
}

#include "generated/MaterialDefinition.reflect_generated.inl"
