#include "MaterialSystemPch.h"
#include "MaterialManager.h"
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

	constexpr const utf8	kMaterialLayoutRegistryFileStem[] = "MaterialLayoutRegistry";
	constexpr size_t		kMaterialLayoutRegistryFileStemLength = sizeof(kMaterialLayoutRegistryFileStem) - 1;

	constexpr const utf8	kBinaryPath[] = "Binary";
	constexpr size_t		kBinaryPathLength = sizeof(kBinaryPath) - 1;

	constexpr const utf8	kMaterialLayoutRegistryBinaryExtension[] = ".bin";
	constexpr size_t 		kMaterialLayoutRegistryBinaryExtensionLength = sizeof(kMaterialLayoutRegistryBinaryExtension) - 1;

	constexpr const utf8	kMaterialLayoutBinaryExtension[] = ".kem";
	constexpr size_t		kMaterialLayoutBinaryExtensionLength = sizeof(kMaterialLayoutBinaryExtension) - 1;

	constexpr const utf8	kShaderCacheBinaryExtension[] = ".keshader";
	constexpr size_t		kShaderCacheBinaryExtensionLength = sizeof(kShaderCacheBinaryExtension) - 1;

#if defined KEYH_DEV
	constexpr const utf8	kMaterialLayoutRegistryRawExtension[] = ".json";
	constexpr size_t 		kMaterialLayoutRegistryRawExtensionLength = sizeof(kMaterialLayoutRegistryRawExtension) - 1;

	constexpr const utf8	kMaterialLayoutRawExtension[] = ".material";
	constexpr size_t 		kMaterialLayoutRawExtensionLength = sizeof(kMaterialLayoutRawExtension) - 1;
#endif

#if defined KEYH_SHADER_COMPILER_ENABLED
	constexpr const utf8	kMaterialShaderExtension[] = ".hlsl";
	constexpr size_t 		kMaterialShaderExtensionLength = sizeof(kMaterialShaderExtension) - 1;
#endif 

	static const StaticStringA& addMaterialDirectoryPathsFromFolder(const StaticStringA& folderPath, Vector<StaticStringA>& materialDirectoryPaths)
	{
		constexpr const utf8	kMaterialFolderPath[] = "Material";
		constexpr size_t		kMaterialFolderPathLength = sizeof(kMaterialFolderPath) - 1;

		StaticBufferA<kMaxPathLength> materialDirectoryPath;
		materialDirectoryPath.format("%s\\%s", folderPath.c_str(), kMaterialFolderPath);

		return materialDirectoryPaths.emplace_back(materialDirectoryPath.getBuffer(), materialDirectoryPath.size());
	}

	MaterialManager::MaterialManager(
		RhiBackendManager* rhiBackendManager
#if defined KEYH_SHADER_COMPILER_ENABLED
		, ShaderCompiler* shaderCompiler
#endif
	)
		: _rhiBackendManager(rhiBackendManager)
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
		updateForceRebuildFlag();

		prepareMaterialDirectoryPaths();

		// Import MaterialLayoutRegistry from all material directories
		importMaterialLayoutRegistry(_materialDirectoryPaths);
	}

	void MaterialManager::updateForceRebuildFlag()
	{
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		if (commandLineManager.isCommandLinesRegistered() == false)
		{
			KEYH_ASSERT_DEV(false, "Command lines are not registered. Please call CommandLineManager::registerCommandLines() before updating force rebuild flag.");
			return;
		}
		_forceRebuildMaterialLayout = commandLineManager.isCommandLinePresent("ForceRebuildMaterialLayout");
	}

	StaticStringA MaterialManager::getMaterialLayoutRegistryBinaryPath(const StaticStringA& materialDirectoryPath)
	{
		StaticBufferA<kMaxPathLength> materialBinaryFilePath;
		materialBinaryFilePath.format("%s\\%s", materialDirectoryPath.c_str(), kBinaryPath);
		return StaticStringA(materialBinaryFilePath.getBuffer(), materialBinaryFilePath.size());
	}

	StaticStringA MaterialManager::getMaterialLayoutBinaryPath(const StaticStringA& materialDirectoryPath)
	{
		return getMaterialLayoutRegistryBinaryPath(materialDirectoryPath);
	}

	StaticStringA MaterialManager::getShaderCacheBinaryPath(const StaticStringA& materialDirectoryPath)
	{
		StaticBufferA<kMaxPathLength> pipelineBinaryFilePath;
		pipelineBinaryFilePath.format("%s\\%s\\%s", materialDirectoryPath.c_str(), kBinaryPath, _rhiBackendManager->getBackendTypeName().c_str());
		return StaticStringA(pipelineBinaryFilePath.getBuffer(), pipelineBinaryFilePath.size());
	}

	void MaterialManager::prepareMaterialDirectoryPaths()
	{
		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		for (const StringViewA& resourcePath : resourcePathManager.getOrderedResourcePaths())
		{
			StaticStringA resourcePathString(resourcePath.c_str(), resourcePath.size());
			addMaterialDirectoryPathsFromFolder(resourcePathString, _materialDirectoryPaths);
		}

		for (const StaticStringA& materialDirectoryPath : _materialDirectoryPaths)
		{
			FileUtil::createDirectory(materialDirectoryPath.c_str());

			StaticStringA materialBinaryPath = getMaterialLayoutRegistryBinaryPath(materialDirectoryPath);
			FileUtil::createDirectory(materialBinaryPath.c_str());

			StaticStringA materialLayoutBinaryPath = getMaterialLayoutBinaryPath(materialDirectoryPath);
			FileUtil::createDirectory(materialLayoutBinaryPath.c_str());

			StaticStringA shaderCacheBinaryPath = getShaderCacheBinaryPath(materialDirectoryPath);
			FileUtil::createDirectory(shaderCacheBinaryPath.c_str());
		}
	}

	void MaterialManager::importMaterialLayoutRegistry(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			const StaticStringA materialBinaryPath = getMaterialLayoutRegistryBinaryPath(directoryPath);

			StaticBufferA<kMaxPathLength> materialLayoutRegistryBinaryPath;
			materialLayoutRegistryBinaryPath.format("%s\\%s%s", materialBinaryPath.c_str(), kMaterialLayoutRegistryFileStem, kMaterialLayoutRegistryBinaryExtension);

			bool isMaterialLayoutRegistryBinaryLatest = FileUtil::isFileExist(materialLayoutRegistryBinaryPath.getBuffer());

#if defined KEYH_DEV

			StaticBufferA<kMaxPathLength> materialLayoutRegistryJsonPath;
			materialLayoutRegistryJsonPath.format("%s\\%s%s", directoryPath.c_str(), kMaterialLayoutRegistryFileStem, kMaterialLayoutRegistryRawExtension);

			isMaterialLayoutRegistryBinaryLatest = isMaterialLayoutRegistryBinaryLatest && FileUtil::getFileTimeStamp(materialLayoutRegistryBinaryPath.getBuffer()) >= FileUtil::getFileTimeStamp(materialLayoutRegistryJsonPath.getBuffer());
#endif

			MaterialLayoutRegistry materialLayoutRegistry;

			if (isMaterialLayoutRegistryBinaryLatest)
			{
				ReflectSerializer::deserializeFromBinary(materialLayoutRegistryBinaryPath.getBuffer(), &materialLayoutRegistry);
			}
#if defined KEYH_DEV
			else
			{
				ReflectSerializer::deserializeFromJson(materialLayoutRegistryJsonPath.getBuffer(), &materialLayoutRegistry);

				// If Binary is not latest, export to binary file
				ReflectSerializer::serializeToBinary(materialLayoutRegistryBinaryPath.getBuffer(), &materialLayoutRegistry);
			}
#endif
			importMaterialLayout(directoryPath, materialLayoutRegistry);
			_materialLayoutRegistry.mergeMaterialLayoutRegistry(materialLayoutRegistry);
		}
	}

	void MaterialManager::importMaterialLayout(const StaticStringA& directoryPath, const MaterialLayoutRegistry& materialLayoutRegistry)
	{
		const StaticStringA binaryPath = getMaterialLayoutBinaryPath(directoryPath);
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

#if defined KEYH_SHADER_COMPILER_ENABLED
				{
					StaticBufferA<kMaxPathLength> materialHlslFilePath;
					materialHlslFilePath.format("%s\\%s%s", directoryPath.c_str(), materialName.c_str(), kMaterialShaderExtension);
					StaticStringA materialHlslFilePathString(materialHlslFilePath.getBuffer(), materialHlslFilePath.size());
					_materialHlslFilePathMap.insert(materialName, keyh::move(materialHlslFilePathString));					
				}

				{
					StaticBufferA<kMaxPathLength> materialShaderCachePath;
					materialShaderCachePath.format("%s\\%s%s", binaryPath.c_str(), materialName.c_str(), kShaderCacheBinaryExtension);
					StaticStringA materialShaderCachePathString(materialShaderCachePath.getBuffer(), materialShaderCachePath.size());
					_materialShaderCachePathMap.insert(materialName, keyh::move(materialShaderCachePathString));
				}
#endif

				StaticBufferA<kMaxPathLength> materialLayoutBinaryPath;
				materialLayoutBinaryPath.format("%s\\%s%s", binaryPath.c_str(), materialName.c_str(), kMaterialLayoutBinaryExtension);

				bool isMaterialLayoutBinaryLatest = FileUtil::isFileExist(materialLayoutBinaryPath.getBuffer());

#if defined KEYH_DEV
				StaticBufferA<kMaxPathLength> materialLayoutRawPath;
				materialLayoutRawPath.format("%s\\%s%s", directoryPath.c_str(), materialName.c_str(), kMaterialLayoutRawExtension);

				isMaterialLayoutBinaryLatest = isMaterialLayoutBinaryLatest && FileUtil::getFileTimeStamp(materialLayoutBinaryPath.getBuffer()) >= FileUtil::getFileTimeStamp(materialLayoutRawPath.getBuffer());
#endif

				Ptr<MaterialLayout> materialLayout = makePtr<MaterialLayout>();

				if (isMaterialLayoutBinaryLatest)
				{
					ReflectSerializer::deserializeFromBinary(materialLayoutBinaryPath.getBuffer(), materialLayout.get());
				}
#if defined KEYH_DEV
				else
				{
					MaterialDefinition materialDefinition;
					ReflectSerializer::deserializeFromJson(materialLayoutRawPath.getBuffer(), &materialDefinition);
					materialDefinition.initialize();
					materialDefinition.initializeMaterialLayout(materialLayout.get());

					// If Binary is not latest, export to binary file
					ReflectSerializer::serializeToBinary(materialLayoutBinaryPath.getBuffer(), materialLayout.get());
				}
#endif
				_materialLayouts.insert(materialName, keyh::move(materialLayout));

			}
		}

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
