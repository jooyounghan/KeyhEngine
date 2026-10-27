#include "RhiSystemPch.h"
#include "MaterialGroupManager.h"
#include "MaterialConstant.h"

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
		importReflectObjectFiles<MaterialGroupRegistry>(
			kMaterialGroupRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}

	const Vector<FlyweightStringA>& MaterialGroupManager::getMaterialNames(const FlyweightStringA& groupName) const
	{
		MaterialGroupTable::ConstFindResult findResult = _materialGroupTable.find(groupName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Material group not found[%s]", groupName.c_str());
			static const Vector<FlyweightStringA> emptyVector;
			return emptyVector;
		}
		return *findResult.value();
	}

	const StringViewA& MaterialGroupManager::getMaterialDirectory(const FlyweightStringA& materialName) const
	{
		MaterialDirectoryMap::ConstFindResult findResult = _materialDirectories.find(materialName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Material directory not found[%s]", materialName.c_str());
			static const StringViewA emptyStringView;
			return emptyStringView;
		}
		return *findResult.value();
	}

	void MaterialGroupManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		_materialDirectories.insert(reflectObjectName, StringViewA(directoryPath.c_str(), directoryPath.length()));
		return static_cast<MaterialGroupRegistry*>(reflectObject)->mergeToMaterialGroupTable(_materialGroupTable);
	}
}
#include "generated/MaterialGroupManager.reflect_generated.cpp.inl"
