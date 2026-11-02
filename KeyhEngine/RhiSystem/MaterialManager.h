#pragma once

namespace keyh
{
	class IRhiDevice;
	class MaterialGroupManager;
	class MaterialLayoutManager;
	class Material;

	class MaterialManager
	{
	public:
		MaterialManager(IRhiDevice* rhiDevice);
		~MaterialManager();

	public:
		inline MaterialGroupManager* getMaterialGroupManager() const { return _materialGroupManager.get(); }
		inline MaterialLayoutManager* getMaterialLayoutManager() const { return _materialLayoutManager.get(); }

	private:
		IRhiDevice*						_rhiDevice = nullptr;	
		Ptr<MaterialGroupManager>		_materialGroupManager;
		Ptr<MaterialLayoutManager>		_materialLayoutManager;

	private:
		constexpr static size_t kAlignment = 256;

	public:
		Ptr<Material> createMaterial(const FlyweightStringA& materialName);
	};

}

