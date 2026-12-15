#pragma once

namespace keyh
{
	class IRhiDevice;
	class RhiUploadManager;
	class MaterialGroupManager;
	class MaterialDataManager;
	class Material;

	class MaterialManager
	{
	public:
		MaterialManager(
			IRhiDevice* rhiDevice
			, RhiUploadManager* uploadManager
		);
		~MaterialManager();

	public:
		inline MaterialGroupManager* getMaterialGroupManager() const { return _materialGroupManager.get(); }
		inline MaterialDataManager* getMaterialDataManager() const { return _materialDataManager.get(); }

	private:
		IRhiDevice*						_rhiDevice = nullptr;	
		RhiUploadManager*				_uploadManager = nullptr;

	private:
		Ptr<MaterialGroupManager>		_materialGroupManager;
		Ptr<MaterialDataManager>		_materialDataManager;

	public:
		Ptr<Material> createMaterial(const FlyweightStringA& materialName);

	public:
		bool prepareMaterial(Material* material) const;
		bool initializeMaterialGpuData(Material* material) const;
	};

}

