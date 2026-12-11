#include "RhiSystemPch.h"
#include "ShaderRegistryManager.h"

#include "ShaderBuildConstants.h"
#include "ShaderCacheManager.h"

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
			enginePathBuffer.format("%s\\Shader", enginePath.c_str());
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
	{
		_shaderCacheManager = makePtr<ShaderCacheManager>(
			getShaderDirectories()
			, rhiBackendManager
			, materialGroupManager
			, shaderCompiler
			, kForceRebuildShader
		);

		importReflectObjectFiles<ShaderRegistry>(
			kShaderRegistryFileName
			, kJsonExtension
		);
	}

	ShaderRegistryManager::~ShaderRegistryManager()
	{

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
			const FlyweightStringA& shaderEntryName = bucket.key();
			const Vector<ShaderEntryPoint>& shaderEntryPoints = bucket.value();
			_shaderCacheManager->importShaderCache(
				directoryPath
				, shaderEntryName
				, shaderEntryPoints
			);
		}
	}

	const ShaderCache* ShaderRegistryManager::getShaderCache(ShaderID shaderID) const
	{
		const ShaderCacheMap& shaderCacheMap = _shaderCacheManager->getShaderCacheMap();
		typename ShaderCacheMap::ConstFindResult findResult = shaderCacheMap.find(shaderID);
		if (findResult.isFound() == false)
		{
			KEYH_ASSERT_DEV_ARGS(false, "Shader cache not found[%s]", ShaderTag::getShaderCacheName(shaderID).c_str());
			return nullptr;
		}
		return findResult.value()->get();
	}
}
#include "generated/ShaderRegistryManager.reflect_generated.cpp.inl"
