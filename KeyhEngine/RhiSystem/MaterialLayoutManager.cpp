#include "RhiSystemPch.h"
#include "MaterialLayoutManager.h"
#include "MaterialConstant.h"

#include "MaterialLayout.h"
#include "MaterialDefinition.h"

namespace keyh
{
	MaterialLayoutManager::MaterialLayoutManager(const Vector<StaticStringA>& materialDirectories)
		: IReflectObjectManager(materialDirectories, kForceRebuildMaterialFlag)
	{
		importReflectObjectFiles<MaterialDefinition, MaterialLayout>(
			kMaterialLayoutRawExtension
			, kMaterialLayoutBinaryExtension
		);
	}
	
	void MaterialLayoutManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		MaterialLayout* importedLayout = static_cast<MaterialLayout*>(reflectObject);
		Ptr<MaterialLayout> materialLayout = makePtr<MaterialLayout>(keyh::move(*importedLayout));

		MaterialLayoutMap::FindResult findResult = _materialLayouts.find(reflectObjectName);
		if (findResult.isFound() == true)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Duplicate material layout found[%s]", reflectObjectName.c_str());
			return;
		}

		_materialLayouts.insert(reflectObjectName, keyh::move(materialLayout));
	}

	const MaterialLayout* MaterialLayoutManager::getMaterialLayout(const FlyweightStringA& layoutName) const
	{
		MaterialLayoutMap::ConstFindResult findResult = _materialLayouts.find(layoutName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Material layout not found[%s]", layoutName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<MaterialDefinition, MaterialLayout>(const MaterialDefinition& rawData, MaterialLayout& binaryData)
	{
		for (const MaterialBitFlagViewDesc& bitFlagViewDesc : rawData._materialBitFlagViewDescs)
		{
			binaryData._materialBitFlagViews.insert(bitFlagViewDesc._materialBitFlagName, bitFlagViewDesc._bitOffset);
		}

		for (const MaterialParameterViewDesc& paramViewDesc : rawData._materialParameterViewDescs)
		{
			MaterialParameterViews::InsertResult insertResult = binaryData._materialParameterViews.insert(paramViewDesc._materialParameterName, MaterialParameterView());
			MaterialParameterView& materialParameterView = insertResult.value();
			materialParameterView._offset = paramViewDesc._offset;
			materialParameterView._parameterType = paramViewDesc._parameterType;
		}
		binaryData._templateMemoryBlock = rawData._templateMemoryBlock;
	}
}
#pragma endregion