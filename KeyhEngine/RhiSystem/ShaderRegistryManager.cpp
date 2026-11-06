#include "RhiSystemPch.h"
#include "ShaderRegistryManager.h"

#include "ShaderBuildConstants.h"
#include "RhiBackendManager.h"
#include "MaterialGroupManager.h"

#include "ShaderCache.h"
#include "ShaderCompiler.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(ShaderEntryPoint);
	KEYH_REFLECT_DEFINE_BODY(ShaderRegistry);

	const Vector<StaticStringA>& ShaderRegistryManager::getShaderDirectories()
	{
		static Vector<StaticStringA> _shaderDirectories;
		if (_shaderDirectories.empty())
		{
			CommandLineManager& commandLineManager = CommandLineManager::getInstance();
			const StaticStringA& enginePath = commandLineManager.getCommandLineArgument("EngineResourcePath");

			StaticBufferA<kMaxPathLength> enginePathBuffer;
			enginePathBuffer.format("%s\\Pipeline", enginePath.c_str());
			_shaderDirectories.push_back(StaticStringA(enginePathBuffer.getBuffer(), enginePathBuffer.size()));
		}

		return _shaderDirectories;
	}

	ShaderRegistryManager::ShaderRegistryManager(
		const RhiBackendManager* rhiBackendManager
		, const MaterialGroupManager* materialGroupManager
		, const ShaderCompiler* shaderCompiler
	)
		: JsonReflectObjectLoader(getShaderDirectories())
		, _rhiBackendManager(rhiBackendManager)
		, _materialGroupManager(materialGroupManager)
		, _shaderCompiler(shaderCompiler)
	{

		// 아래 함수들 좀 리팩토링
		CommandLineManager& commandLineManager = CommandLineManager::getInstance();
		_forceRebuildShaderCache = commandLineManager.isCommandLinePresent(kForceRebuildShader);

		for (const StaticStringA& reflectObjectDirectory : _reflectObjectDirectories)
		{
			const StaticStringA binaryDirectoryPath = getBackendBinaryDirectoryPath(reflectObjectDirectory.c_str(), _rhiBackendManager->getBackendType());
			FileUtil::createDirectories(binaryDirectoryPath.c_str());
		}

		importReflectObjectFiles<ShaderRegistry>(
			kShaderRegistryFileName
			, kJsonExtension
		);
	}

	ShaderRegistryManager::~ShaderRegistryManager()
	{

	}

	struct ShaderReference
	{
		FlyweightStringA		_shaderName;
		FlyweightStringA		_materialName;
		ResourceID<ShaderTag>	_shaderID;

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

	void ShaderRegistryManager::processImportedReflectObject(
		const StaticStringA& directoryPath
		, const FlyweightStringA& reflectObjectName
		, IReflectObject* reflectObject
	)
	{
		const ShaderRegistry* shaderRegistry = static_cast<ShaderRegistry*>(reflectObject);
		const ShaderEntryPointMap& shaderEntryPointMap = shaderRegistry->getShaderEntryPointMap();
		for (const HashBucket<FlyweightStringA, Vector<ShaderEntryPoint>>& bucket : shaderEntryPointMap)
		{
			const FlyweightStringA& shaderName = bucket.key();
			const Vector<ShaderEntryPoint>& shaderEntryPoints = bucket.value();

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
				bool needImportRawFile = IReflectObjectImporter::isRawFileImportRequired(
					shaderCacheFilePath.c_str()
					, materialFilePath.c_str()
					, _forceRebuildShaderCache
				);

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
	}

	const ShaderCache* ShaderRegistryManager::getShaderCache(ResourceID<ShaderTag> shaderID) const
	{
		typename ShaderCacheMap::ConstFindResult findResult = _shaderCaches.find(shaderID);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Shader cache not found[%s]", ShaderTag::getShaderCacheName(shaderID).c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/ShaderRegistryManager.reflect_generated.cpp.inl"