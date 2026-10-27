#pragma once
#include "MaterialConstant.h"
#include "IReflectObjectManager.h"

namespace keyh
{
	using MaterialGroupTable = HashMap<FlyweightStringA, Vector<FlyweightStringA>>;
	class REFLECTIVE(MaterialGroupRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialGroupRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialGroupTable")
		MaterialGroupTable _materialGroupTable;

	public:
		inline const MaterialGroupTable& getMaterialGroupTable() const { return _materialGroupTable; }

	public:
		void mergeToMaterialGroupTable(MaterialGroupTable& materialGroupTable);
	};

	class MaterialGroupManager : public IReflectObjectManager
	{
	public:
		MaterialGroupManager(const Vector<StaticStringA>& materialDirectories);
		~MaterialGroupManager() override = default;

	public:
		inline MaterialGroupTable& getMaterialGroupTable() { return _materialGroupTable; }

	private:
		virtual void processImportedReflectObject(IReflectObject* reflectObject) override;

	private:
		MaterialGroupTable							_materialGroupTable;
	};
}

#include "generated/MaterialLayoutManager.reflect_generated.inl"
