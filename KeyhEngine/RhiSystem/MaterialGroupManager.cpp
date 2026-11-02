#include "RhiSystemPch.h"
#include "MaterialGroupManager.h"
#include "ShaderBuildConstants.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialGroupRegistry);

	void MaterialGroupRegistry::mergeToMaterialGroupTable(
		const StaticStringA& directoryPath
		, MaterialGroupTable& materialGroupTable
		, MaterialDirectoryMap& materialDirectoryMap
	)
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
							continue;
						}
					}

					if (isDuplicate == false)
					{
						existingMaterialNames.push_back(materialName);
						materialDirectoryMap.insert(materialName, StringViewA(directoryPath.c_str(), directoryPath.length()));
					}
				}
			}
			else
			{
				materialGroupTable.insert(groupName, materialNames);
				for (const FlyweightStringA& materialName : materialNames)
				{
					materialDirectoryMap.insert(materialName, StringViewA(directoryPath.c_str(), directoryPath.length()));
				}
			}
		}
	}

	MaterialGroupManager::MaterialGroupManager(const Vector<StaticStringA>& materialDirectories)
		: IReflectObjectManager(materialDirectories, kForceRebuildMaterial)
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
		return static_cast<MaterialGroupRegistry*>(reflectObject)->mergeToMaterialGroupTable(
			directoryPath
			, _materialGroupTable
			, _materialDirectories
		);
	}
}
#include "generated/MaterialGroupManager.reflect_generated.cpp.inl"
