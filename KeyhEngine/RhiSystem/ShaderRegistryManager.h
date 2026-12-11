#pragma once
#include "RhiEnum.h"
#include "ShaderCommon.h"
#include "ShaderEntryPoint.h"
#include "IReflectObjectLoader.h"

namespace keyh
{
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
	class ShaderCacheManager;

	class ShaderRegistryManager : public JsonReflectObjectLoader
	{
	public:
		ShaderRegistryManager(
			const RhiBackendManager* rhiBackendManager
			, const MaterialGroupManager* materialGroupManager
			, const ShaderCompiler* shaderCompiler
		);
		virtual ~ShaderRegistryManager() override;

	public:
		static const Vector<StaticStringA>& getShaderDirectories();

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		const ShaderCache* getShaderCache(ShaderID shaderID) const;

	private:
		Ptr<ShaderCacheManager> _shaderCacheManager;
	};
}

#include "generated/ShaderRegistryManager.reflect_generated.inl"
