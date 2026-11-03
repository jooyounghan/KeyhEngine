#pragma once

namespace keyh
{
	class IRhiDevice;
	class MaterialGroupManager;
	class MaterialDataManager;
	class Material;

	class MaterialManager
	{
	public:
		MaterialManager(IRhiDevice* rhiDevice);
		~MaterialManager();

	public:
		inline MaterialGroupManager* getMaterialGroupManager() const { return _materialGroupManager.get(); }
		inline MaterialDataManager* getMaterialDataManager() const { return _materialDataManager.get(); }

	private:
		IRhiDevice*						_rhiDevice = nullptr;	
		Ptr<MaterialGroupManager>		_materialGroupManager;
		Ptr<MaterialDataManager>		_materialDataManager;

	private:
		constexpr static size_t kAlignment = 256;

	public:
		Ptr<Material> createMaterial(const FlyweightStringA& materialName);
	};

}

