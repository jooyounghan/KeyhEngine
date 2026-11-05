#include "RhiSystemPch.h"
#include "MaterialDataManager.h"
#include "ShaderBuildConstants.h"

#include "MaterialData.h"
#include "MaterialDefinition.h"

namespace keyh
{
	MaterialDataManager::MaterialDataManager(const Vector<StaticStringA>& materialDirectories)
		: IReflectObjectImporter(materialDirectories, kForceRebuildMaterial)
	{
		importReflectObjectFiles<MaterialDefinition, MaterialData>(
			kMaterialDataRawExtension
			, kMaterialDataBinaryExtension
		);
	}
	
	void MaterialDataManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		MaterialData* importedLayout = static_cast<MaterialData*>(reflectObject);
		Ptr<MaterialData> materialData = makePtr<MaterialData>(keyh::move(*importedLayout));

		MaterialDataMap::FindResult findResult = _materialDatas.find(reflectObjectName);
		if (findResult.isFound() == true)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Duplicate material layout found[%s]", reflectObjectName.c_str());
			return;
		}

		_materialDatas.insert(reflectObjectName, keyh::move(materialData));
	}

	const MaterialData* MaterialDataManager::getMaterialData(const FlyweightStringA& materialName) const
	{
		MaterialDataMap::ConstFindResult findResult = _materialDatas.find(materialName);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Material layout not found[%s]", materialName.c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}

#pragma region RuntimeBuilder
namespace keyh
{
	template<>
	void RuntimeBuilder::build<MaterialDefinition, MaterialData>(const MaterialDefinition& rawData, MaterialData& binaryData)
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