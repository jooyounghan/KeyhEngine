#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialData.h"
#include "IRhiBindlessHandle.h"

namespace keyh
{
	constexpr static size_t kAlignment = 256;

	Material::Material(
		IRhiDevice* rhiDevice
		, const MaterialData* materialData
	)
		: _materialData(materialData)
	{
		const DynamicDataBuffer<byte>& templateMemoryBlock = materialData->getTemplateMemoryBlock();
		const size_t templateMemorySize = templateMemoryBlock.capacity();
		const size_t alignedMemorySize = MemoryUtil::align(templateMemorySize, kAlignment);

		_cpuMaterialMemoryBlock.allocate(templateMemorySize);
		_cpuMaterialMemoryBlock.writeBytes(templateMemoryBlock.getRawBuffer(), templateMemorySize);


		RhiBufferDesc rhiBufferDesc;
		rhiBufferDesc._width = static_cast<uint32>(alignedMemorySize);
		rhiBufferDesc._dimension = EResourceDimension::Buffer;

		_materialBuffer = rhiDevice->createBuffer(rhiBufferDesc, EHeapType::Default);
		_materialBufferBindlessHandle = rhiDevice->createBufferBindlessHandle(_materialBuffer.get());
	}

	Material::~Material()
	{}

	uint32 Material::getMaterialIndex() const 
	{
		return _uploadTicket.isComplete() ? 
			_materialBufferBindlessHandle->getBindlessDescriptorIndex() 
			: UINT32_MAX;
	}
}