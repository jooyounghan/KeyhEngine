#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12Texture.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	D3D12Texture::D3D12Texture(const RhiTextureDesc& desc, Microsoft::WRL::ComPtr<ID3D12Resource> resource)
		: IRhiTexture(desc)
		, _resource(keyh::move(resource))
	{}

	D3D12Texture::D3D12Texture(D3D12Device* device, const RhiTextureDesc& desc)
		: IRhiTexture(desc)
	{
		D3D12_HEAP_PROPERTIES heapProperties = {};
		heapProperties.Type = D3D12HeapTypeInfo::getInfo(EHeapType::Default)._heapType;
		heapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		heapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;

		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		const HRESULT hr = device->getNativeDevice()->CreateCommittedResource(
			&heapProperties,
			D3D12_HEAP_FLAG_NONE,
			&resourceDesc,
			D3D12RhiConverter::toD3D12ResourceStates(desc._resourceStateFlags),
			nullptr,
			IID_PPV_ARGS(&_resource)
		);
		if (FAILED(hr))
			KEYH_ASSERT_ARGS(false, "Failed to create committed texture resource. HRESULT: 0x%X", hr);
	}
}
