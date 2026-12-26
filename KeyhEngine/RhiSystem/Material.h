#pragma once
#include "MaterialParameter.h"
#include "RhiAsyncUploadResource.h"

namespace keyh
{
	class MaterialData;
	class MaterialManager;

	using MateiralKey = uint64;
	static constexpr size_t kMaterialAlignment = 256;

	class REFLECTIVE(Material)
	{
		KEYH_REFLECT_DECLARE_BODY(Material)
		friend class MaterialManager;

	public:
		~Material();
		REMOVE_COPY(Material);
		DEFAULT_MOVE(Material);

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialName")
		FlyweightStringA _materialName;
		KEYH_REFLECT_PROPERTY(PropertyName = "Parameters")
		OwnerVector<MaterialParameter> _parameters;
		KEYH_REFLECT_PROPERTY(PropertyName = "BitFlags")
		Vector<MaterialBitFlag> _bitFlags;

	private:
		inline void setMaterialName(const FlyweightStringA & materialName) { _materialName = materialName; }

	public:
		inline MateiralKey getMaterialKey() const { return _materialName.getHash(); }

	private:
		bool isParameterCompatible(const MaterialParameter* parameter) const;
		bool isBitFlagCompatible(const FlyweightStringA& bitFlagName) const;

	private:
		const MaterialData*			_materialData = nullptr;
		DynamicDataBuffer<byte>		_cpuMaterialMemoryBlock;
		RhiAsyncBindlessBuffer		_materialBindlessBuffer;
		bool						_cpuDataDirty = true;

	public:
		inline const MaterialData* getMaterialData() const { return _materialData; }
		inline const FlyweightStringA& getMaterialName() const { return _materialName; }
		uint32 getMaterialIndex() const;

	public:
		void updateMaterialParameter(Ptr<MaterialParameter> parameter);
		void updateMaterialBitFlag(const FlyweightStringA& bitFlagName, bool value);
		void resetMaterialParameter(const FlyweightStringA& parameterName);
		void resetMaterialBitFlag(const FlyweightStringA& bitFlagName);

	public:
		bool updateCpuData(bool forceUpdate = false);

	public:
		bool requestGpuUpload();
	};
}
#include "generated/Material.reflect_generated.inl"