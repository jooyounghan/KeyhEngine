#pragma once
#include "IReflectObjectLoader.h"

namespace keyh
{
	using MaterialGroupTable = HashMap<FlyweightStringA, Vector<FlyweightStringA>>;
	using MaterialDirectoryMap = HashMap<FlyweightStringA, StringViewA>;

	class REFLECTIVE(MaterialGroupRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialGroupRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialGroupTable")
		MaterialGroupTable _materialGroupTable;

	public:
		inline const MaterialGroupTable& getMaterialGroupTable() const { return _materialGroupTable; }

	public:
		void mergeToMaterialGroupTable(
			const StaticStringA& directoryPath
			, MaterialGroupTable& materialGroupTable
			, MaterialDirectoryMap& materialDirectoryMap
		);
	};

	class MaterialGroupManager : public JsonReflectObjectLoader
	{
	public:
		explicit MaterialGroupManager(const Vector<StaticStringA>& materialDirectories);
		~MaterialGroupManager() override = default;

	public:
		const Vector<FlyweightStringA>& getMaterialNames(const FlyweightStringA& groupName) const;
		const StringViewA&				getMaterialDirectory(const FlyweightStringA& materialName) const;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	private:
		MaterialGroupTable		_materialGroupTable;
		MaterialDirectoryMap	_materialDirectories;
	};
}

#include "generated/MaterialGroupManager.reflect_generated.inl"
