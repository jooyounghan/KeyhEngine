#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialData.h"
#include "IRhiBufferView.h"

namespace keyh
{
	Material::Material(
		const MaterialData* materialData
		, Ptr<IRhiBuffer>&& materialBuffer
		, Ptr<IRhiBufferView>&& materialBufferView
	)
		: _materialData(materialData)
		, _materialBuffer(keyh::move(materialBuffer))
		, _materialBufferView(keyh::move(materialBufferView))
	{
		const DynamicDataBuffer<byte>& templateMemoryBlock = materialData->getTemplateMemoryBlock();
		const size_t templateMemorySize = templateMemoryBlock.capacity();
		_cpuMaterialMemoryBlock.allocate(templateMemorySize);
		_cpuMaterialMemoryBlock.writeBytes(templateMemoryBlock.getRawBuffer(), templateMemorySize);
	}

	Material::~Material()
	{}

	uint32 Material::getMaterialIndex() const 
	{
		return _materialBufferView->getBindlessDescriptorIndex(); 
	}
}