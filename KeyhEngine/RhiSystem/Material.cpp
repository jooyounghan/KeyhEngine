#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialLayout.h"
#include "IRhiBufferView.h"

namespace keyh
{
	Material::Material(IRhiDevice* rhiDevice, const MaterialLayout* materialLayout)
		: _materialLayout(materialLayout)
	{
		const DynamicDataBuffer<byte>& templateMemoryBlock = materialLayout->getTemplateMemoryBlock();
		const size_t templateMemorySize = templateMemoryBlock.capacity();
		KEYH_ASSERT_DEV(templateMemorySize % 16 == 0, "Template memory size must be a multiple of 16.");

		constexpr size_t kAlignment = 256;

		size_t alignedMemorySize = MemoryUtil::align(templateMemorySize, kAlignment);
		_cpuMaterialMemoryBlock.allocate(alignedMemorySize);
		_cpuMaterialMemoryBlock.writeBytes(templateMemoryBlock.getRawBuffer(), templateMemorySize);

		RhiBufferDesc rhiBufferDesc;
		rhiBufferDesc._width = static_cast<uint32>(alignedMemorySize);
		rhiBufferDesc._format = EResourceFormat::Unknown;

		_materialBuffer = rhiDevice->createBuffer(rhiBufferDesc, EHeapType::Upload);

		if (_materialBuffer != nullptr && templateMemorySize > 0)
		{
			void* mappedData = _materialBuffer->map();
			if (mappedData != nullptr)
			{
				memcpy(mappedData, _cpuMaterialMemoryBlock.getRawBuffer(), templateMemorySize);
				_materialBuffer->unmap();
			}
		}

		_materialBufferView = rhiDevice->createUniformBufferView(_materialBuffer.get());
	}

	Material::~Material()
	{}

	uint32 Material::getMaterialIndex() const 
	{
		return _materialBufferView->getBindlessDescriptorIndex(); 
	}
}