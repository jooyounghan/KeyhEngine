#pragma once
namespace keyh
{
#if defined KEYH_SHADER_COMPILER_ENABLED
	class ShaderCompiler;
#endif
	class RhiBackendManager;
	class MaterialLayout;
	class MaterialIncludeHandler;

	using MaterialGroupTable = HashMap<FlyweightStringA, Vector<FlyweightStringA>>;
	class REFLECTIVE(MaterialLayoutRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialLayoutRegistry)

	REFLECT_PRIVATE:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialGroupTables")
		MaterialGroupTable _materialGroupTables;

	public:
		inline const MaterialGroupTable& getMaterialGroupTables() const { return _materialGroupTables; }

	public:
		void mergeMaterialLayoutRegistry(MaterialLayoutRegistry& materialLayoutRegistry);
	};

	class MaterialManager
	{
	public:
		MaterialManager(
			RhiBackendManager* rhiBackendManager
#if defined KEYH_SHADER_COMPILER_ENABLED
			, ShaderCompiler* shaderCompiler
#endif
		);
		~MaterialManager();

	private:
		RhiBackendManager* _rhiBackendManager = nullptr;

	private:
		bool					_forceRebuildMaterialLayout = false;
		Vector<StaticStringA>	_materialDirectoryPaths;

	public:
		using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;

	private:
		MaterialLayoutRegistry			_materialLayoutRegistry;
		MaterialLayoutMap				_materialLayouts;

	public:
		void initialize();

	private:
		void updateForceRebuildFlag();

	private:
		StaticStringA getMaterialLayoutRegistryBinaryPath(const StaticStringA& materialDirectoryPath);
		StaticStringA getMaterialLayoutBinaryPath(const StaticStringA& materialDirectoryPath);
		StaticStringA getShaderCacheBinaryPath(const StaticStringA& materialDirectoryPath);

	private:
		void prepareMaterialDirectoryPaths();
		void importMaterialLayoutRegistry(const Vector<StaticStringA>& directoryPaths);

	private:
		void importMaterialLayout(const StaticStringA& directoryPath, const MaterialLayoutRegistry& materialLayoutRegistry);

	public:
		const Vector<FlyweightStringA>& getMaterialVariantNames(const FlyweightStringA& materialName);

#if defined KEYH_SHADER_COMPILER_ENABLED
	public:
		using MaterialIncludeHandlerMap = HashMap<FlyweightStringA, Microsoft::WRL::ComPtr<IDxcIncludeHandler>>;
		using MaterialDirectoryMap = HashMap<FlyweightStringA, StaticStringA>;

	private:
		ShaderCompiler*				_shaderCompiler = nullptr;
		MaterialDirectoryMap		_materialHlslFilePathMap;
		MaterialDirectoryMap		_materialShaderCachePathMap;
		MaterialIncludeHandlerMap	_materialIncludeHandlers;

	public:
		const StaticStringA&			getMaterialHlslFilePath(const FlyweightStringA& materialName);
		const StaticStringA&			getMaterialShaderCachePath(const FlyweightStringA& materialName);
		IDxcIncludeHandler*				requestMaterialIncludeHandler(const FlyweightStringA& materialName);

	public:
		void clearMaterialIncludeHandlers();
#endif
	};
}

#include "generated/MaterialManager.reflect_generated.inl"
