#pragma once
#include "IReflectObjectManager.h"

namespace keyh
{
	class REFLECTIVE(ShaderRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(ShaderRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "ShaderName")
		Vector<FlyweightStringA> _shaderNames;

	public:
		inline const Vector<FlyweightStringA>& getShaderNames() const { return _shaderNames; }
	};


	class MaterialGroupManager;

	class ShaderRegistry;

	enum class ShaderID : size_t
	{
		kInvalid = 0,
	};

	class ShaderRegistryManager : public IReflectObjectManager
	{
	public:
		ShaderRegistryManager(
			const Vector<StaticStringA>& shaderDirectories
			, const MaterialGroupManager* materialGroupManager
		);
		~ShaderRegistryManager() = default;

	private:
		virtual void processImportedReflectObject(
			const StaticStringA& directoryPath
			, const FlyweightStringA& reflectObjectName
			, IReflectObject* reflectObject
		) override;

	public:
		static ShaderID getShaderID(const FlyweightStringA& shaderName);
		static ShaderID getShaderID(const FlyweightStringA& shaderName, const FlyweightStringA& materialName);

	private:
		const MaterialGroupManager* _materialGroupManager;
	};
}

