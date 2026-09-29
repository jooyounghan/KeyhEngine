#include "MaterialSystemPch.h"
#include "MaterialManager.h"

#ifdef KEYH_DEV
#include "MaterialDefinition.h"
#endif

#if defined KEYH_PLATFORM_WINDOWS
#include "ShaderCompiler.h"
#include "MaterialIncludeHandler.h"
#endif

#include "MaterialLayout.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(MaterialLayoutRegistry);

	void MaterialLayoutRegistry::mergeMaterialGroupTables(const MaterialGroupTable& otherMaterialGroupTables)
	{
		for (const HashBucket<FlyweightStringA, Vector<FlyweightStringA>>& bucket : otherMaterialGroupTables)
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
							KEYH_ASSERT_DEV(false, "Duplicate material name '%s' found in group '%s'.", materialName.c_str(), groupName.c_str());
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
	}

	constexpr const utf8	kMaterialBinaryFileExtension[] = "kem";
	constexpr size_t		kMaterialBinaryFileExtensionLength = sizeof(kMaterialBinaryFileExtension) - 1;

	static const StaticStringA& addMaterialDirectoryPathsFromFolder(const StaticStringA& folderPath, Vector<StaticStringA>& materialDirectoryPaths)
	{
		constexpr const utf8	kMaterialFolderPath[] = "\\Material";
		constexpr size_t		kMaterialFolderPathLength = sizeof(kMaterialFolderPath) - 1;

		StaticBufferA<kMaxPathLength> materialDirectoryPath;
		materialDirectoryPath.write(folderPath.c_str(), folderPath.size());
		materialDirectoryPath.write(kMaterialFolderPath, kMaterialFolderPathLength);

		return materialDirectoryPaths.emplace_back(materialDirectoryPath.getBuffer(), materialDirectoryPath.size());
	}

	static StaticStringA getMaterialBinaryPath(const StaticStringA& materialDirectoryPath)
	{
		constexpr const utf8	kMaterialBinaryPath[] = "\\Binary";
		constexpr size_t		kMaterialBinaryPathLength = sizeof(kMaterialBinaryPath) - 1;
		StaticBufferA<kMaxPathLength> materialBinaryFilePath;
		materialBinaryFilePath.write(materialDirectoryPath.c_str(), materialDirectoryPath.size());
		materialBinaryFilePath.write(kMaterialBinaryPath, kMaterialBinaryPathLength);
		return StaticStringA(materialBinaryFilePath.getBuffer(), materialBinaryFilePath.size());
	}

	MaterialManager::MaterialManager(
#if defined KEYH_PLATFORM_WINDOWS
		ShaderCompiler* shaderCompiler
	)
		: _shaderCompiler(shaderCompiler)
#else
	)
#endif
	{
		updateForceRebuildFlag();

		prepareMaterialDirectoryPaths();

		// Import MaterialLayoutRegistry from all material directories
		importMaterialLayoutRegistry(_materialDirectoryPaths);
		
		// Import MaterialLayout from all material directories		
		{
			_materialLayouts.clear();
			importMaterialLayout(_materialDirectoryPaths);
#if defined(KEYH_DEV)
			// If DEV, load MaterialDefinition from XML and export MaterialLayout to Binary
			importMaterialDefinitions(_materialDirectoryPaths);
#endif
		}
	}

	MaterialManager::~MaterialManager()
	{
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

	void MaterialManager::prepareMaterialDirectoryPaths()
	{
		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		const StaticStringA& commonResourcePath = resourcePathManager.getCommonResourcePath();
		addMaterialDirectoryPathsFromFolder(commonResourcePath, _materialDirectoryPaths);

		const StaticStringA& projectResourcePath = resourcePathManager.getProjectResourcePath();
		addMaterialDirectoryPathsFromFolder(projectResourcePath, _materialDirectoryPaths);\

		for (const StaticStringA& materialDirectoryPath : _materialDirectoryPaths)
		{
			FileUtil::createDirectory(materialDirectoryPath.c_str());

			StaticStringA materialBinaryPath = getMaterialBinaryPath(materialDirectoryPath);
			FileUtil::createDirectory(materialBinaryPath.c_str());
		}
	}

	void MaterialManager::importMaterialLayoutRegistry(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			constexpr const utf8	kMaterialLayoutRegistryFileStem[] = "\\MaterialLayoutRegistry";
			constexpr size_t		kMaterialLayoutRegistryFileStemLength = sizeof(kMaterialLayoutRegistryFileStem) - 1;

			constexpr const utf8	kMaterialLayoutRegistryBinaryExtension[] = ".bin";
			constexpr size_t 		kMaterialLayoutRegistryBinaryExtensionLength = sizeof(kMaterialLayoutRegistryBinaryExtension) - 1;

			const StaticStringA materialBinaryPath = getMaterialBinaryPath(directoryPath);
			StaticBufferA<kMaxPathLength> materialLayoutRegistryBinaryFilePath;
			materialLayoutRegistryBinaryFilePath.write(directoryPath.c_str(), directoryPath.size());
			materialLayoutRegistryBinaryFilePath.write(kMaterialLayoutRegistryFileStem, kMaterialLayoutRegistryFileStemLength);
			materialLayoutRegistryBinaryFilePath.write(kMaterialLayoutRegistryBinaryExtension, kMaterialLayoutRegistryBinaryExtensionLength);

			bool isMaterialLayoutBinaryLatest = FileUtil::isFileExist(materialLayoutRegistryBinaryFilePath.getBuffer());

#if defined KEYH_DEV
			constexpr const utf8	kMaterialLayoutRegistryRawExtension[] = ".json";
			constexpr size_t 		kMaterialLayoutRegistryRawExtensionLength = sizeof(kMaterialLayoutRegistryRawExtension) - 1;

			StaticBufferA<kMaxPathLength> materialLayoutRegistryJsonFilePath;
			materialLayoutRegistryJsonFilePath.write(directoryPath.c_str(), directoryPath.size());
			materialLayoutRegistryJsonFilePath.write(kMaterialLayoutRegistryFileStem, kMaterialLayoutRegistryFileStemLength);
			materialLayoutRegistryJsonFilePath.write(kMaterialLayoutRegistryRawExtension, kMaterialLayoutRegistryRawExtensionLength);

			isMaterialLayoutBinaryLatest = isMaterialLayoutBinaryLatest || FileUtil::getFileTimeStamp(materialLayoutRegistryBinaryFilePath.getBuffer()) >= FileUtil::getFileTimeStamp(materialLayoutRegistryJsonFilePath.getBuffer());
#endif

			if (isMaterialLayoutBinaryLatest)
			{
				StringViewA materialLayoutRegistryBinaryFilePathView(materialLayoutRegistryBinaryFilePath.getBuffer(), materialLayoutRegistryBinaryFilePath.size());
				MaterialLayoutRegistry materialLayoutRegistry;
				ReflectSerializer::deserializeFromBinary(materialLayoutRegistryBinaryFilePathView, &materialLayoutRegistry);
				_materialLayoutRegistry.mergeMaterialGroupTables(materialLayoutRegistry.getMaterialGroupTables());
			}
#if defined KEYH_DEV
			else
			{
				StringViewA materialLayoutRegistryFilePathView(materialLayoutRegistryJsonFilePath.getBuffer(), materialLayoutRegistryJsonFilePath.size());
				MaterialLayoutRegistry materialLayoutRegistry;
				ReflectSerializer::deserializeFromJson(materialLayoutRegistryFilePathView, &materialLayoutRegistry);

				// If Binary is not latest, export to binary file
				ReflectSerializer::serializeToBinary(materialLayoutRegistryBinaryFilePath.getBuffer(), &materialLayoutRegistry);
				_materialLayoutRegistry.mergeMaterialGroupTables(materialLayoutRegistry.getMaterialGroupTables());
			}
#endif
		}
	}

	void MaterialManager::importMaterialLayout(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			const StaticStringA materialBinaryPath = getMaterialBinaryPath(directoryPath);

			Vector<FileEntry> materialBinaryFiles = FileUtil::getFileList(materialBinaryPath.c_str(), kMaterialBinaryFileExtension);
			for (const FileEntry& materialBinaryFile : materialBinaryFiles)
			{
				const StaticStringA& materialBinaryFilePath = materialBinaryFile._fileFullPath;
				const StaticStringA& fileStem = materialBinaryFile._fileStem;

				MaterialLayoutMap::FindResult findResult = _materialLayouts.find(fileStem);
				if (findResult.isFound() == true)
				{
					KEYH_ASSERT_DEV_ARGS(false, "MaterialLayout already exists for file: %s", materialBinaryFilePath.c_str());
					continue;
				}

				Ptr<MaterialLayout> materialLayout = makePtr<MaterialLayout>();

				StringViewA materialBinaryFilePathView(materialBinaryFilePath.c_str(), materialBinaryFilePath.size());
				ReflectSerializer::deserializeFromBinary(materialBinaryFilePathView, materialLayout.get());

				_materialLayouts.insert(fileStem, keyh::move(materialLayout));
			}
		}
	}

#if defined KEYH_DEV
	void MaterialManager::importMaterialDefinitions(const Vector<StaticStringA>& directoryPaths)
	{
		for (const StaticStringA& directoryPath : directoryPaths)
		{
			const StaticStringA materialBinaryPath = getMaterialBinaryPath(directoryPath);

			const Vector<FileEntry> rebuildMateiralFileEntries = FileUtil::collectRebuildFileEntry(directoryPath.c_str(), "material", materialBinaryPath.c_str(), kMaterialBinaryFileExtension, _forceRebuildMaterialLayout);

			for (const FileEntry& materialFileEntry : rebuildMateiralFileEntries)
			{
				const StaticStringA& materialFilePath = materialFileEntry._fileFullPath;
				const StaticStringA& materialFileStem = materialFileEntry._fileStem;

				MaterialDefinition materialDefinition;

				StringViewA materialFilePathView(materialFilePath.c_str(), materialFilePath.size());
				ReflectSerializer::deserializeFromJson(materialFilePathView, &materialDefinition);

				materialDefinition.initialize();

				Ptr<MaterialLayout> materialLayout = makePtr<MaterialLayout>();
				materialDefinition.initializeMaterialLayout(materialLayout.get());

				// Need To Export MaterialLayout To Binary File
				{
					StaticBufferA<kMaxPathLength> materialBinaryFilePath;
					materialBinaryFilePath.write(materialBinaryPath.c_str(), materialBinaryPath.size());
					materialBinaryFilePath.write("\\", 1);
					materialBinaryFilePath.write(materialFileStem.c_str(), materialFileStem.size());
					materialBinaryFilePath.write(".", 1);
					materialBinaryFilePath.write(kMaterialBinaryFileExtension, kMaterialBinaryFileExtensionLength);
					ReflectSerializer::serializeToBinary(materialBinaryFilePath.getBuffer(), materialLayout.get());
				}


				_materialLayouts.insert(materialFileStem, keyh::move(materialLayout));
			}
		}
	}
#endif

#if defined KEYH_PLATFORM_WINDOWS
	void MaterialManager::createMaterialIncludeHandlers()
	{
		const StaticStringA tempHlslFilePath = "TempMaterialIncludeHandler.hlsl";

		File file;
		if (!file.load(tempHlslFilePath.c_str()))
		    return;

		Microsoft::WRL::ComPtr<IDxcBlob> materialBlob;
		IDxcUtils* utils = _shaderCompiler->getUtils();
		utils->CreateBlob(
			file.getStringBuffer()
			, file.getFileSize()
			, DXC_CP_UTF8
			, reinterpret_cast<IDxcBlobEncoding**>(materialBlob.GetAddressOf())
		);

		MaterialIncludeHandler materialIncludeHandler(materialBlob);
		// 이렇게 만들어두고 필요할 때 사용
	}
#endif
}
#include "generated/MaterialManager.reflect_generated.cpp.inl"
