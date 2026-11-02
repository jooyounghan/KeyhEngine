#include "RhiSystemPch.h"
#include "MaterialManager.h"

#include "MaterialGroupManager.h"
#include "MaterialLayout.h"
#include "MaterialLayoutManager.h"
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
		_materialLayoutManager = makePtr<MaterialLayoutManager>(materialDirectoryPaths);
	}

	MaterialManager::~MaterialManager()
	{
	}

	Ptr<Material> MaterialManager::createMaterial(const FlyweightStringA& materialName)
	{
		const MaterialLayout* materialLayout = _materialLayoutManager->getMaterialLayout(materialName);
		if (materialLayout == nullptr)
		{
			KEYH_ASSERT_DEV_ARGS(false, "MaterialLayout not found[%s]", materialName.c_str());
			return nullptr;
		}

		const DynamicDataBuffer<byte>& templateMemoryBlock = materialLayout->getTemplateMemoryBlock();
		const size_t templateMemorySize = templateMemoryBlock.capacity();
		const size_t alignedMemorySize = MemoryUtil::align(templateMemorySize, kAlignment);

		RhiBufferDesc rhiBufferDesc;
		rhiBufferDesc._width = static_cast<uint32>(alignedMemorySize);
		rhiBufferDesc._format = EResourceFormat::Unknown;

		Ptr<IRhiBuffer> materialBuffer = _rhiDevice->createBuffer(rhiBufferDesc, EHeapType::Upload);
		void* mappedData = materialBuffer->map();
		if (mappedData != nullptr)
		{
			memcpy(mappedData, templateMemoryBlock.getRawBuffer(), templateMemorySize);
			materialBuffer->unmap();
		}

		Ptr<IRhiBufferView> materialBufferView = _rhiDevice->createUniformBufferView(materialBuffer.get());

		return makePtr<Material>(materialLayout, keyh::move(materialBuffer), keyh::move(materialBufferView));
	}
}
