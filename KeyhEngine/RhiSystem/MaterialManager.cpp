#include "RhiSystemPch.h"
#include "MaterialManager.h"
#include "BaseDataManager.h"
#include "MaterialLayout.h"

#include "RhiBackendManager.h"

#ifdef KEYH_DEV
#include "MaterialDefinition.h"
#endif

#if defined KEYH_SHADER_COMPILER_ENABLED
#include "ShaderCompiler.h"
#include "MaterialIncludeHandler.h"
#endif

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialLayoutRegistry);

	void MaterialLayoutRegistry::mergeMaterialLayoutRegistry(MaterialLayoutRegistry& materialLayoutRegistry)
	{		
		for (const HashBucket<FlyweightStringA, Vector<FlyweightStringA>>& bucket : materialLayoutRegistry._materialGroupTables)
		{
			const FlyweightStringA& groupName = bucket.key();
			const Vector<FlyweightStringA>& materialNames = bucket.value();

			MaterialGroupTable::FindResult findResult = _materialGroupTables.find(groupName);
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
				_materialGroupTables.insert(groupName, materialNames);
			}
		}
		materialLayoutRegistry._materialGroupTables.clear();
	}

	MaterialManager::MaterialManager(
		RhiBackendManager* rhiBackendManager
#if defined KEYH_SHADER_COMPILER_ENABLED
		, ShaderCompiler* shaderCompiler
#endif
	)
		: BaseDataManager("ForceRebuildMaterialLayout", "MaterialLayoutRegistry")
		, _rhiBackendManager(rhiBackendManager)
#if defined KEYH_SHADER_COMPILER_ENABLED
		, _shaderCompiler(shaderCompiler)
#endif
	{

	}

	MaterialManager::~MaterialManager()
	{
	}

	void MaterialManager::initialize()
	{
		BaseDataManager::initialize();

		importDataFiles<MaterialLayoutRegistry, MaterialManager, &MaterialManager::createMaterialLayoutRegistryFromRaw, &MaterialManager::importMaterialLayoutRegistry>();
	}

	bool MaterialManager::isRawDataSupported() const
	{
#if defined KEYH_DEV
		return true;
#else
		return false;
#endif
	}
	void MaterialManager::createMaterialLayoutRegistryFromRaw(const StaticStringA& rawPath, MaterialLayoutRegistry& data) { ReflectSerializer::deserializeFromJson(rawPath.c_str(), &data); }
	void MaterialManager::importMaterialLayoutRegistry(const StaticStringA& directoryPath, MaterialLayoutRegistry& registry)
	{
		importMaterialLayout(directoryPath, registry);
		_materialLayoutRegistry.mergeMaterialLayoutRegistry(registry);
	}

	void MaterialManager::collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths)
	{
		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		for (const StringViewA& resourcePath : resourcePathManager.getOrderedResourcePaths())
		{
			StaticBufferA<kMaxPathLength> materialDirectoryPath;
			materialDirectoryPath.format("%s\\Material", resourcePath.c_str());
			directoryPaths.emplace_back(materialDirectoryPath.getBuffer(), materialDirectoryPath.size());
		}
	}

	void MaterialManager::prepareResourceDirectoryPaths()
	{
		BaseDataManager::prepareResourceDirectoryPaths();
		const Vector<EBackendType> backendTypes = _rhiBackendManager->getSupportedBackendTypes();
		for (const StaticStringA& directoryPath : getResourceDirectoryPaths())
		{
			for (const EBackendType backendType : backendTypes)
			{
				const StaticStringA binaryDirectoryPath = _rhiBackendManager->getBackendBinaryDirectoryPath(directoryPath, backendType);
				FileUtil::createDirectory(binaryDirectoryPath.c_str());
			}
		}
	}

	void MaterialManager::importMaterialLayout(const StaticStringA& directoryPath, const MaterialLayoutRegistry& materialLayoutRegistry)
	{
		const StaticStringA binaryPath = getBinaryDirectoryPath(directoryPath);
		const MaterialGroupTable& materialGroupTable = materialLayoutRegistry.getMaterialGroupTables();

		for (const HashBucket<FlyweightStringA, Vector<FlyweightStringA>>& bucket : materialGroupTable)
		{
			const FlyweightStringA& groupName = bucket.key();
			const Vector<FlyweightStringA>& materialNames = bucket.value();

			for (const FlyweightStringA& materialName : materialNames)
			{
				MaterialLayoutMap::FindResult findResult = _materialLayouts.find(materialName);
				if (findResult.isFound() == true)
				{
					KEYH_ASSERT_DEV_ARGS(false, "MaterialLayout already exists[%s]", materialName.c_str());
					continue;
				}
				_materialDirectoryPathMap.insert(materialName, StaticStringA(directoryPath));

#if defined KEYH_SHADER_COMPILER_ENABLED
				{
					StaticBufferA<kMaxPathLength> materialHlslFilePath;
					materialHlslFilePath.format("%s\\%s%s", directoryPath.c_str(), materialName.c_str(), getShaderExtension());
					StaticStringA materialHlslFilePathString(materialHlslFilePath.getBuffer(), materialHlslFilePath.size());
					_materialHlslFilePathMap.insert(materialName, keyh::move(materialHlslFilePathString));					
				}

				{
					StaticBufferA<kMaxPathLength> materialShaderCachePath;
					materialShaderCachePath.format("%s\\%s%s", binaryPath.c_str(), materialName.c_str(), getShaderCacheExtension());
					StaticStringA materialShaderCachePathString(materialShaderCachePath.getBuffer(), materialShaderCachePath.size());
					_materialShaderCachePathMap.insert(materialName, keyh::move(materialShaderCachePathString));
				}
#endif

				StaticBufferA<kMaxPathLength> materialLayoutRawPath;
					materialLayoutRawPath.format("%s\\%s%s", directoryPath.c_str(), materialName.c_str(), getMaterialSourceExtension());
			const StaticStringA materialLayoutBinaryPath = getBinaryFilePath(directoryPath, materialName.c_str(), getMaterialLayoutExtension());

				Ptr<MaterialLayout> materialLayout = makePtr<MaterialLayout>();
				loadDataFile<MaterialLayout, MaterialManager, &MaterialManager::createMaterialLayoutFromRaw>(materialLayoutBinaryPath, StaticStringA(materialLayoutRawPath.getBuffer(), materialLayoutRawPath.size()), materialLayout.get());
				_materialLayouts.insert(materialName, keyh::move(materialLayout));

			}
		}

	}

	void MaterialManager::createMaterialLayoutFromRaw(const StaticStringA& rawPath, MaterialLayout& layout)
	{
		MaterialDefinition materialDefinition;
		ReflectSerializer::deserializeFromJson(rawPath.c_str(), &materialDefinition);
		materialDefinition.initialize();
		materialDefinition.initializeMaterialLayout(&layout);
	}

	const Vector<FlyweightStringA>& MaterialManager::getMaterialVariantNames(const FlyweightStringA& materialName)
	{
		const MaterialGroupTable& materialGroupTables = _materialLayoutRegistry.getMaterialGroupTables();
		MaterialGroupTable::ConstFindResult findResult = materialGroupTables.find(materialName);
		if (findResult.isFound())
		{
			return *findResult.value();
		}

		static const Vector<FlyweightStringA> empty;
		return empty;
	}

	const StaticStringA& MaterialManager::getMaterialDirectoryPath(const FlyweightStringA& materialName) const
	{
		HashMap<FlyweightStringA, StaticStringA>::ConstFindResult findResult = _materialDirectoryPathMap.find(materialName);
		KEYH_ASSERT(findResult.isFound(), "Material directory must be registered before requesting its path.");
		return *findResult.value();
	}

#if defined KEYH_SHADER_COMPILER_ENABLED
	const StaticStringA& MaterialManager::getMaterialHlslFilePath(const FlyweightStringA& materialName)
	{
		MaterialDirectoryMap::FindResult findResult = _materialHlslFilePathMap.find(materialName);
		if (findResult.isFound())
		{
			return *findResult.value();
		}

		return StaticStringA::Empty;
	}

	const StaticStringA& MaterialManager::getMaterialShaderCachePath(const FlyweightStringA& materialName)
	{
		MaterialDirectoryMap::FindResult findResult = _materialShaderCachePathMap.find(materialName);
		if (findResult.isFound())
		{
			return *findResult.value();
		}

		return StaticStringA::Empty;
	}

	IDxcIncludeHandler* MaterialManager::requestMaterialIncludeHandler(const FlyweightStringA& materialName)
	{
		MaterialIncludeHandlerMap::FindResult materialIncludeHandlerFindResult = _materialIncludeHandlers.find(materialName);
		if (materialIncludeHandlerFindResult.isFound())
		{
			return materialIncludeHandlerFindResult.value()->Get();
		}

		MaterialDirectoryMap::FindResult materialHlslFilePathFindResult = _materialHlslFilePathMap.find(materialName);
		if (!materialHlslFilePathFindResult.isFound())
		{
			return nullptr;
		}

		File file;
		if (!file.load(materialHlslFilePathFindResult.value()->c_str()))
		    return nullptr;

 		Microsoft::WRL::ComPtr<IDxcBlob> materialBlob;
		IDxcUtils* utils = _shaderCompiler->getUtils();
		utils->CreateBlob(
			file.getStringBuffer()
			, static_cast<uint32>(file.getFileSize())
			, DXC_CP_UTF8
			, reinterpret_cast<IDxcBlobEncoding**>(materialBlob.GetAddressOf())
		);

		Microsoft::WRL::ComPtr<IDxcIncludeHandler> materialIncludeHandler = Microsoft::WRL::Make<MaterialIncludeHandler>(materialBlob);
		if (materialIncludeHandler == nullptr)
		{
			KEYH_ASSERT(false, "Failed to create the material include handler.");
			return nullptr;
		}
		MaterialIncludeHandlerMap::InsertResult insertResult = _materialIncludeHandlers.insert(materialName, keyh::move(materialIncludeHandler));

		return insertResult.value().Get();
	}

	void MaterialManager::clearMaterialIncludeHandlers()
	{
		_materialIncludeHandlers.clear();
	}
#endif
}
#include "generated/MaterialManager.reflect_generated.cpp.inl"
