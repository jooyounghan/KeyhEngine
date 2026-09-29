#pragma once
namespace keyh
{
#if defined KEYH_PLATFORM_WINDOWS
	class ShaderCompiler;
#endif

	class MaterialLayout;
	class MaterialIncludeHandler;

	using MaterialGroupTable = HashMap<FlyweightStringA, Vector<FlyweightStringA>>;
	class REFLECTIVE(MaterialLayoutRegistry)
	{
		KEYH_REFLECT_DECLARE_BODY(MaterialLayoutRegistry)

	private:
		KEYH_REFLECT_PROPERTY(PropertyName = "MaterialGroupTables")
		MaterialGroupTable _materialGroupTables;

	public:
		inline const MaterialGroupTable& getMaterialGroupTables() { return _materialGroupTables; }

	public:
		void mergeMaterialLayoutRegistry(MaterialLayoutRegistry& materialLayoutRegistry);
	};

	class MaterialManager
	{
	public:
		MaterialManager(
#if defined KEYH_PLATFORM_WINDOWS
			ShaderCompiler* shaderCompiler
#endif
		);
		~MaterialManager();
		
	public:
		void initialize();

	private:
		bool					_forceRebuildMaterialLayout = false;
		Vector<StaticStringA>	_materialDirectoryPaths;

	public:
		using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;
		using MaterialIncludeHandlerMap = HashMap<FlyweightStringA, Ptr<MaterialIncludeHandler>>;

	private:
		MaterialLayoutRegistry			_materialLayoutRegistry;
		MaterialLayoutMap				_materialLayouts;
		MaterialIncludeHandlerMap		_materialIncludeHandlers;

	private:
		void updateForceRebuildFlag();

	private:
		void prepareMaterialDirectoryPaths();
		void importMaterialLayoutRegistry(const Vector<StaticStringA>& directoryPaths);

	private:
		void importMaterialLayout(const Vector<StaticStringA>& directoryPaths);
#if defined KEYH_DEV
		void importMaterialDefinitions(const Vector<StaticStringA>& directoryPaths);
#endif

#if defined KEYH_PLATFORM_WINDOWS
	private:
		ShaderCompiler* _shaderCompiler = nullptr;

	private:
		void createMaterialIncludeHandlers();
#endif
	};
}

#include "generated/MaterialManager.reflect_generated.inl"
