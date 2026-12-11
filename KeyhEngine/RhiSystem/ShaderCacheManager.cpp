#include "RhiSystemPch.h"
#include "ShaderCacheManager.h"

#include "ShaderBuildConstants.h"

#include "ShaderCache.h"
#include "ShaderCompiler.h"
#include "ShaderEntryPoint.h"
#include "RhiBackendManager.h"
#include "MaterialGroupManager.h"

namespace keyh
{
	ShaderCacheManager::ShaderCacheManager(
		const Vector<StaticStringA>& reflectObjectDirectories
		, const RhiBackendManager* rhiBackendManager
		, const MaterialGroupManager* materialGroupManager
		, const ShaderCompiler* shaderCompiler
		, const utf8* forceRebuildCommandLineName
	)
		: IReflectObjectImporter(reflectObjectDirectories, forceRebuildCommandLineName, rhiBackendManager->getBackendType())
		, _rhiBackendManager(rhiBackendManager)
		, _materialGroupManager(materialGroupManager)
		, _shaderCompiler(shaderCompiler)
	{

	}

	ShaderCacheManager::~ShaderCacheManager()
	{}

	struct ShaderReference
	{
		FlyweightStringA        _shaderName;
		FlyweightStringA        _materialName;
		ResourceID<ShaderTag>    _shaderID;

		explicit ShaderReference(const FlyweightStringA& shaderName, const FlyweightStringA& materialName)
			: _shaderName(shaderName)
			, _materialName(materialName)
			, _shaderID(ShaderTag::getShaderID(shaderName, materialName))
		{}

		explicit ShaderReference(const FlyweightStringA& shaderName)
			: _shaderName(shaderName)
			, _materialName(FlyweightStringA::Empty)
			, _shaderID(ShaderTag::getShaderID(shaderName))
		{}
	};

	static Vector<ShaderReference> collectShaderReferences(
		const FlyweightStringA& shaderName
		, const MaterialGroupManager* materialGroupManager
	)
	{
		Vector<ShaderReference> shaderReferences;
		const Vector<FlyweightStringA>& materialNames = materialGroupManager->getMaterialNames(shaderName);
		if (materialNames.empty())
		{
			shaderReferences.emplace_back(shaderName);
		}
		else
		{
			for (const FlyweightStringA& materialName : materialNames)
			{
				shaderReferences.emplace_back(shaderName, materialName);
			}
		}
		return shaderReferences;
	}

	void ShaderCacheManager::importShaderCache(
		const StaticStringA& directoryPath
		, const FlyweightStringA& shaderName
		, const Vector<ShaderEntryPoint>& shaderEntryPoints
	)
	{
		Vector<ShaderReference> shaderReferences = collectShaderReferences(shaderName, _materialGroupManager);
		for (const ShaderReference& shaderReference : shaderReferences)
		{
			const FlyweightStringA& shaderName = shaderReference._shaderName;
			const StaticStringA shaderFilePath = IReflectObjectManager::getRawFilePath(directoryPath.c_str(), shaderName.c_str(), kShaderExtension);
			const StringViewA shaderFilePathView = StringViewA(shaderFilePath.c_str(), shaderFilePath.length());

			const StringViewA shaderIncludePathView = StringViewA(directoryPath.c_str(), directoryPath.length());

			StaticStringA materialFilePath = StaticStringA::Empty;
			const FlyweightStringA& materialName = shaderReference._materialName;
			if (materialName.empty() == false)
			{
				const StringViewA& materialDirectory = _materialGroupManager->getMaterialDirectory(materialName);
				materialFilePath = IReflectObjectManager::getRawFilePath(materialDirectory.c_str(), materialName.c_str(), kShaderExtension);
			}
			StringViewA materialFilePathView = StringView(materialFilePath.c_str(), materialFilePath.length());

			const StaticStringA shaderCacheName = ShaderTag::getShaderCacheName(shaderReference._shaderID);
			const StaticStringA shaderCacheFilePath = IReflectObjectManager::getBackendBinaryFilePath(directoryPath, shaderCacheName.c_str(), kShaderCacheExtension, _rhiBackendManager->getBackendType());

			Ptr<ShaderCache> shaderCache = makePtr<ShaderCache>();
#if defined KEYH_SHADER_COMPILER_ENABLED
			bool needImportRawFile = isRawFileImportRequired(
				shaderCacheFilePath.c_str()
				, shaderFilePath.c_str()
				, _forceRebuildEnabled
			);
			if (needImportRawFile == false && materialFilePath.empty() == false)
				needImportRawFile = isRawFileImportRequired(shaderCacheFilePath.c_str(), materialFilePath.c_str(), false);

			if (needImportRawFile)
			{
#if defined(KEYH_DEV)
				constexpr bool useDebugOption = true;
#else
				constexpr bool useDebugOption = false;
#endif

				// Compile Shader and Serialize as ShaderCache
				for (const ShaderEntryPoint& shaderEntryPoint : shaderEntryPoints)
				{
					const FlyweightStringA& entryPointName = shaderEntryPoint._entryPointName;
					const FlyweightStringA& shaderCompileversion = shaderEntryPoint._shaderCompileVersion;

					StringViewA entryPointView = StringViewA(entryPointName.c_str(), entryPointName.length());
					StringViewA shaderCompileVersionView = StringViewA(shaderCompileversion.c_str(), shaderCompileversion.length());

					ShaderBlob shaderBlob;
					bool shaderCompileSuccess = _shaderCompiler->compileShader(
						shaderFilePathView
						, shaderIncludePathView
						, materialFilePathView
						, entryPointView
						, shaderCompileVersionView
						, useDebugOption
						, shaderBlob
					);

					if (shaderCompileSuccess == false)
					{
						KEYH_ASSERT_DEV_ARGS(false, "");
						continue;
					}

					shaderCache->_shaderBlobs.insert(shaderEntryPoint._shaderStage, keyh::move(shaderBlob));
				}
				ReflectSerializer::serializeToBinary(shaderCacheFilePath.c_str(), shaderCache.get());
			}
			else
#endif
			{
				// Load ShaderCache
				ReflectSerializer::deserializeFromBinary(shaderCacheFilePath.c_str(), shaderCache.get());
			}
			shaderCache->postDeserialize();
			_shaderCaches.insert(shaderReference._shaderID, keyh::move(shaderCache));
		}
	}

	void ShaderCacheManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		KEYH_ASSERT_DEV(false, "ShaderCacheManager::processImportedReflectObject not implemented");
	}
}
