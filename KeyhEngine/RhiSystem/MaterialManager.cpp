#include "RhiSystemPch.h"
#include "MaterialManager.h"

#include "MaterialGroupManager.h"
#include "MaterialData.h"
#include "MaterialDataManager.h"
#include "Material.h"

#include "IRhiBuffer.h"
#include "IRhiBufferView.h"

namespace keyh
{
	MaterialManager::MaterialManager(IRhiDevice* rhiDevice)
		: _rhiDevice(rhiDevice)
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
		const size_t templateMemorySize = templateMemoryBlock.capacity();
		const size_t alignedMemorySize = MemoryUtil::align(templateMemorySize, kAlignment);

		RhiBufferDesc rhiBufferDesc;
		rhiBufferDesc._width = static_cast<uint32>(alignedMemorySize);
		rhiBufferDesc._dimension = EResourceDimension::Buffer;

		Ptr<IRhiBuffer> materialBuffer = _rhiDevice->createBuffer(rhiBufferDesc, EHeapType::Upload);
		void* mappedData = materialBuffer->map();
		if (mappedData != nullptr)
		{
			memcpy(mappedData, templateMemoryBlock.getRawBuffer(), templateMemorySize);
			materialBuffer->unmap();
		}

		Ptr<IRhiBufferView> materialBufferView = _rhiDevice->createUniformBufferView(materialBuffer.get());

		return makePtr<Material>(materialData, keyh::move(materialBuffer), keyh::move(materialBufferView));
	}
}
