#include "RhiSystemPch.h"
#include "MaterialManager.h"

#include "MaterialGroupManager.h"
#include "MaterialData.h"
#include "MaterialDataManager.h"
#include "Material.h"

#include "IRhiBuffer.h"
#include "IRhiBindlessHandle.h"
#include "RhiUploadManager.h"

namespace keyh
{
	MaterialManager::MaterialManager(
		IRhiDevice* rhiDevice
		, RhiUploadManager* uploadManager
	)
		: _rhiDevice(rhiDevice)
		, _uploadManager(uploadManager)
	{
		KEYH_ASSERT(_rhiDevice != nullptr, "MaterialManager requires an RHI device at construction.");
		KEYH_ASSERT(_uploadManager != nullptr, "MaterialManager requires an upload manager at construction.");

		ResourcePathManager& resourcePathManager = ResourcePathManager::getInstance();
		const Vector<StringViewA> orderedResourcePaths = resourcePathManager.getOrderedResourcePaths();

		Vector<StaticStringA> materialDirectoryPaths;
		for (const StringViewA& resourcePath : orderedResourcePaths)
		{
			StaticBufferA<kMaxPathLength> materialPathBuffer;
			materialPathBuffer.format("%s\\Material", resourcePath.c_str());

			StaticStringA materialPath = StaticStringA(materialPathBuffer.getBuffer(), materialPathBuffer.size());
			materialDirectoryPaths.push_back(materialPath);
		}

		_materialGroupManager = makePtr<MaterialGroupManager>(materialDirectoryPaths);
		_materialDataManager = makePtr<MaterialDataManager>(materialDirectoryPaths);
	}

	MaterialManager::~MaterialManager()
	{
	}

	bool MaterialManager::prepareMaterial(Material* material) const
	{
		if (material == nullptr)
			return false;

		const MaterialData* materialData = _materialDataManager->getMaterialData(material->_materialName);
		if (materialData == nullptr)
			return false;

		if (material->_materialData != nullptr && material->_materialData != materialData)
		{
			KEYH_ASSERT_ARGS(false, "Material '%s' has already been prepared with a different material data.", material->_materialName.c_str());
			return false;
		}

		if (material->_materialData != materialData)
		{
			material->_materialData = materialData;
		}
		return material->updateCpuData(true);
	}

	bool MaterialManager::initializeMaterialGpuData(Material* material) const
	{
		if (material == nullptr || material->_cpuDataDirty || material->_cpuMaterialMemoryBlock.size() == 0)
			return false;

		if (material->_materialBindlessBuffer.getResource() != nullptr)
			return true;

		RhiBufferDesc desc;
		desc._dimension = EResourceDimension::Buffer;
		desc._width = static_cast<uint32>(MemoryUtil::align(material->_cpuMaterialMemoryBlock.size(), kMaterialAlignment));

		material->_materialBindlessBuffer = RhiAsyncBindlessBuffer(
			_rhiDevice, _uploadManager, desc
			, material->_cpuMaterialMemoryBlock.getRawBuffer()
		);

		return material->_materialBindlessBuffer.getResource() != nullptr
			&& material->_materialBindlessBuffer.getResourceView() != nullptr;
	}

	Ptr<Material> MaterialManager::createMaterial(const FlyweightStringA& materialName)
	{
		Ptr<Material> material = makePtr<Material>();
		material->setMaterialName(materialName);

		if (prepareMaterial(material.get()) == false)
			return nullptr;

		return material;
	}
}