#include "RhiSystemPch.h"
#include "ShaderRegistryManager.h"
#include "MaterialConstant.h"
#include "MaterialGroupManager.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(ShaderRegistry);

	ShaderRegistryManager::ShaderRegistryManager(
		const Vector<StaticStringA>& shaderDirectories
		, const MaterialGroupManager* materialGroupManager
	)
		: IReflectObjectManager(shaderDirectories, kForceRebuildShader)
		, _materialGroupManager(materialGroupManager)
	{
		importReflectObjectFiles<ShaderRegistry>(
			kShaderRegistryFileName
			, kJsonExtension
			, kBinaryExtension
		);
	}

	void ShaderRegistryManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		const ShaderRegistry* shaderRegistry = static_cast<ShaderRegistry*>(reflectObject);
		const Vector<FlyweightStringA>& shaderNames = shaderRegistry->getShaderNames();
		for (const FlyweightStringA& shaderName : shaderNames)
		{
			const Vector<FlyweightStringA>& materialNames = _materialGroupManager->getMaterialNames(shaderName);
			if (materialNames.empty())
			{
				for (const FlyweightStringA& materialName : materialNames)
				{
					ShaderID shaderID = getShaderID(shaderName, materialName);
					const StringViewA& materialDirectory = _materialGroupManager->getMaterialDirectory(materialName);

				}
			}
			else
			{
				ShaderID shaderID = getShaderID(shaderName);
			}
		}
	
	}
	ShaderID ShaderRegistryManager::getShaderID(const FlyweightStringA& shaderName)
	{
		return static_cast<ShaderID>(shaderName.getHash());
	}
	ShaderID ShaderRegistryManager::getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName)
	{
		return static_cast<ShaderID>(shaderName.getHash() ^ materialName.getHash());
	}
}
