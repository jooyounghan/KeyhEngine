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

	Ptr<Material> MaterialManager::createMaterial(const FlyweightStringA& materialName)
	{
		const MaterialData* materialData = _materialDataManager->getMaterialData(materialName);
		if (materialData == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "MaterialData not found[%s]", materialName.c_str());
			return nullptr;
		}

		const DynamicDataBuffer<byte>& templateMemoryBlock = materialData->getTemplateMemoryBlock();

		Ptr<Material> material = makePtr<Material>(_rhiDevice, materialData);
		material->_uploadTicket = _uploadManager->requestBufferUpload(
			material->getMaterialBuffer()
			, templateMemoryBlock.getRawBuffer(), templateMemoryBlock.capacity()
		);

		return material;
	}
}
