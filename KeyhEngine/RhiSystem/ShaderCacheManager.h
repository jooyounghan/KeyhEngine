#pragma once
#include "ShaderCommon.h"
#include "IReflectObjectImporter.h"

namespace keyh
{
	class RhiBackendManager;
	class MaterialGroupManager;
	class ShaderCompiler;
	class ShaderCache;
	class ShaderEntryPoint;

	using ShaderCacheMap = HashMap<ResourceID<ShaderTag>, Ptr<ShaderCache>>;

	class ShaderCacheManager : public IReflectObjectImporter
	{
	public:
		ShaderCacheManager(
			const Vector<StaticStringA>& reflectObjectDirectories
			, const RhiBackendManager* rhiBackendManager
			, const MaterialGroupManager* materialGroupManager
			, const ShaderCompiler* shaderCompiler
			, const utf8* forceRebuildCommandLineName
		);
		virtual ~ShaderCacheManager() override;

	private:
		const RhiBackendManager*		_rhiBackendManager;
		const MaterialGroupManager*		_materialGroupManager;
		const ShaderCompiler*			_shaderCompiler;

	private:
		ShaderCacheMap _shaderCaches;
		
	public:
		void importShaderCache(
			const StaticStringA& directoryPath
			, const FlyweightStringA& shaderEntryName
			, const Vector<ShaderEntryPoint>& shaderEntryPoints
		);

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		inline const ShaderCacheMap& getShaderCacheMap() const { return _shaderCaches; }
	};
}

