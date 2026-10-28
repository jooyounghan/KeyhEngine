#pragma once
#include "RhiEnum.h"
#include "IReflectObjectManager.h"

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

	enum class ShaderID : size_t
	{
		kInvalid = 0,
	};

	using ShaderCacheMap = HashMap<ShaderID, Ptr<ShaderCache>>;

	class ShaderRegistryManager : public IReflectObjectManager
	{
	public:
		ShaderRegistryManager(
			const Vector<StaticStringA>& shaderDirectories
			, const RhiBackendManager* rhiBackendManager
			, const MaterialGroupManager* materialGroupManager
			, const ShaderCompiler* shaderCompiler
		);
		~ShaderRegistryManager() = default;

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

	public:
		static ShaderID			getShaderID(const FlyweightStringA& shaderName);
		static ShaderID			getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName);
		static StaticStringA	getShaderCacheName(ShaderID shaderID);

	private:
		const RhiBackendManager*	_rhiBackendManager;
		const MaterialGroupManager* _materialGroupManager;
		const ShaderCompiler*		_shaderCompiler;
	};
}

#include "generated/ShaderRegistryManager.reflect_generated.inl"
