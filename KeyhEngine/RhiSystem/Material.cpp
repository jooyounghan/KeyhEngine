#include "RhiSystemPch.h"
#include "Material.h"
#include "MaterialLayout.h"
#include "IRhiBufferView.h"

namespace keyh
{
	Material::Material(
		const MaterialLayout* materialLayout
		, Ptr<IRhiBuffer>&& materialBuffer
		, Ptr<IRhiBufferView>&& materialBufferView
	)
		: _materialLayout(materialLayout)
		, _materialBuffer(keyh::move(materialBuffer))
		, _materialBufferView(keyh::move(materialBufferView))
	{
		const DynamicDataBuffer<byte>& templateMemoryBlock = materialLayout->getTemplateMemoryBlock();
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