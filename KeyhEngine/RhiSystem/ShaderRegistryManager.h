#pragma once
#include "RhiEnum.h"
#include "ShaderTag.h"
#include "IReflectObjectLoader.h"
#include "IReflectObjectImporter.h"

namespace keyh
{
	class REFLECTIVE(ShaderEntryPoint)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderEntryPoint)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "Stage")
		EShaderStage _shaderStage;

		KEYH_REFLECT_PROPERTY(PropertyName = "EntryPoint")
		FlyweightStringA _entryPointName;

		KEYH_REFLECT_PROPERTY(PropertyName = "CompileVersion")
		FlyweightStringA _shaderCompileVersion;
	};

	using ShaderEntryPointMap = HashMap<FlyweightStringA, Vector<ShaderEntryPoint>>;

	class REFLECTIVE(ShaderRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderEntryPointMap")
		ShaderEntryPointMap _shaderEntryPointMap;

	public:
		inline const ShaderEntryPointMap& getShaderEntryPointMap() const { return _shaderEntryPointMap; }
	};

	class RhiBackendManager;
	class MaterialGroupManager;
	class ShaderCompiler;
	class ShaderCache;

	using ShaderCacheMap = HashMap<ResourceID<ShaderTag>, Ptr<ShaderCache>>;

	class ShaderRegistryManager : public JsonReflectObjectLoader
	{
	public:
		ShaderRegistryManager(
			const RhiBackendManager* rhiBackendManager
			, const MaterialGroupManager* materialGroupManager
			, const ShaderCompiler* shaderCompiler
		);
		~ShaderRegistryManager();

	private:
		static Vector<StaticStringA> _shaderDirectories;

	public:
		static const Vector<StaticStringA>& getShaderDirectories();

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	private:
		ShaderCacheMap _shaderCaches;

	public:
		const ShaderCache* getShaderCache(ShaderID shaderID) const;

	private:
		const RhiBackendManager*	_rhiBackendManager;
		const MaterialGroupManager*	_materialGroupManager;
		const ShaderCompiler*		_shaderCompiler;

	private:
		bool _forceRebuildShaderCache = false;
	};
}

#include "generated/ShaderRegistryManager.reflect_generated.inl"
