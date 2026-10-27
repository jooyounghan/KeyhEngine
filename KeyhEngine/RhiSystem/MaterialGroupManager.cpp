#include "RhiSystemPch.h"
#include "MaterialGroupManager.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialGroupRegistry);

	void MaterialGroupRegistry::mergeToMaterialGroupTable(MaterialGroupTable& materialGroupTable)
	{
		for (const HashBucket<FlyweightStringA, Vector<FlyweightStringA>>& bucket : _materialGroupTable)
		{
			const FlyweightStringA& groupName = bucket.key();
			const Vector<FlyweightStringA>& materialNames = bucket.value();

			MaterialGroupTable::FindResult findResult = materialGroupTable.find(groupName);
			if (findResult.isFound() == true)
			{
				Vector<FlyweightStringA>& existingMaterialNames = *findResult.value();
				for (const FlyweightStringA& materialName : materialNames)
				{
					bool isDuplicate = false;
					for (const FlyweightStringA& existingMaterialName : existingMaterialNames)
					{
						if (existingMaterialName == materialName)
						{
							KEYH_ASSERT_DEV_ARGS(false, "Duplicate material name '%s' found in group '%s'.", materialName.c_str(), groupName.c_str());
							isDuplicate = true;
							break;
						}
					}

					if (isDuplicate == false)
						existingMaterialNames.push_back(materialName);
				}
			}
			else
			{
				materialGroupTable.insert(groupName, materialNames);
			}
		}
	}

	MaterialGroupManager::MaterialGroupManager(const Vector<StaticStringA>& materialDirectories)
		: IReflectObjectManager(materialDirectories, kForceRebuildMaterialFlag)
	{
		importReflectObjectFile<MaterialGroupRegistry>(kMaterialGroupRegistryFileName, kJsonExtension, kBinaryExtension);
	}

	void MaterialGroupManager::processImportedReflectObject(IReflectObject* reflectObject)
	{
		return static_cast<MaterialGroupRegistry*>(reflectObject)->mergeToMaterialGroupTable(_materialGroupTable);
	}
}
#include "generated/MaterialLayoutManager.reflect_generated.cpp.inl"
