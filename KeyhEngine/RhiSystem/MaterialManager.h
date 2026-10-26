#pragma once
namespace keyh
{
	class IRhiDevice;
	class RhiBackendManager;
	class BaseDataManager;
	class MaterialLayout;
	class MaterialIncludeHandler;
	class Material;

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

	class MaterialManager : public BaseDataManager
	{
	public:
		MaterialManager(IRhiDevice* rhiDevice, RhiBackendManager* rhiBackendManager);
		~MaterialManager();

	private:
		IRhiDevice* _rhiDevice = nullptr;
		RhiBackendManager* _rhiBackendManager = nullptr;

	public:
		using MaterialLayoutMap = HashMap<FlyweightStringA, Ptr<MaterialLayout>>;

	private:
		MaterialLayoutRegistry						_materialLayoutRegistry;
		MaterialLayoutMap							_materialLayouts;
		HashMap<FlyweightStringA, StaticStringA>	_materialDirectoryPathMap;

	public:
		virtual void initialize() override;

	private:
		virtual void prepareResourceDirectoryPaths() override;

	private:
		virtual bool isRawDataSupported() const override;
		virtual void collectResourceDirectoryPaths(Vector<StaticStringA>& directoryPaths) override;

	public:
		void createMaterialLayoutRegistryFromRaw(const StaticStringA& rawPath, MaterialLayoutRegistry& data);
		void importMaterialLayoutRegistry(const StaticStringA& directoryPath, MaterialLayoutRegistry& data);

	private:
		void importMaterialLayout(const StaticStringA& directoryPath, const MaterialLayoutRegistry& materialLayoutRegistry);

	public:
		void createMaterialLayoutFromRaw(const StaticStringA& rawPath, MaterialLayout& layout);
		const Vector<FlyweightStringA>& getMaterialVariantNames(const FlyweightStringA& materialName);
		const StaticStringA& getMaterialDirectoryPath(const FlyweightStringA& materialName) const;

#if defined KEYH_SHADER_COMPILER_ENABLED
	public:
		using MaterialDirectoryMap = HashMap<FlyweightStringA, StaticStringA>;

	private:
		MaterialDirectoryMap			_materialHlslFilePathMap;

	public:
		const StaticStringA&			getMaterialHlslFilePath(const FlyweightStringA& materialName);
#endif

	public:
		Ptr<Material> createMaterial(const FlyweightStringA& materialName);
	};
}

#include "generated/MaterialManager.reflect_generated.inl"

