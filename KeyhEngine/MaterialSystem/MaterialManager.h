#pragma once
namespace keyh
{
#if defined KEYH_PLATFORM_WINDOWS
	class ShaderCompiler;
#endif

	class MaterialLayoutRegistry;
	class MaterialLayout;
	class MaterialIncludeHandler;

	class MaterialManager
	{
	public:
		MaterialManager(
#if defined KEYH_PLATFORM_WINDOWS
			ShaderCompiler* shaderCompiler
#endif
		);
		~MaterialManager();
		
	private:
		bool					_forceRebuildMaterialLayout = false;
		Vector<StaticStringA>	_materialDirectoryPaths;

	public:
		using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;
		using MaterialIncludeHandlerMap = HashMap<FlyweightStringA, Ptr<MaterialIncludeHandler>>;

	private:
		Ptr<MaterialLayoutRegistry>		_materialLayoutRegistry;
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

