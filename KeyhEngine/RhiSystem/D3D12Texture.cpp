#include "RhiSystemPch.h"
#include "D3D12Texture.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	D3D12Texture::D3D12Texture(
		ID3D12Device* device
		, const RhiTextureDesc& desc
	)
		: IRhiTexture(desc)
		, _device(device)
	{
		KEYH_ASSERT(_device != nullptr, "D3D12Texture requires a device at construction.");
		D3D12_HEAP_PROPERTIES heapProperties = {};
		heapProperties.Type = D3D12HeapTypeInfo::getInfo(EHeapType::Default)._heapType;
		heapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		heapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;

		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		const HRESULT hr = _device->CreateCommittedResource(
			&heapProperties,
			D3D12_HEAP_FLAG_NONE,
			&resourceDesc,
			D3D12RhiConverter::toD3D12ResourceStates(desc._resourceStateFlags),
			nullptr,
			IID_PPV_ARGS(&_resource)
		);

		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create committed texture resource. HRESULT: 0x%X", hr);
			return;
		}

		initializeUploadFootprints();
	}

	D3D12Texture::D3D12Texture(
		const RhiTextureDesc& desc
		, Microsoft::WRL::ComPtr<ID3D12Resource> resource
	)
		: IRhiTexture(desc)
		, _resource(keyh::move(resource))
	{
		KEYH_ASSERT(_resource != nullptr, "D3D12Texture requires a resource when wrapping an existing texture.");
		HRESULT hr = _resource->GetDevice(IID_PPV_ARGS(&_device));
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to get D3D12 device from resource. HRESULT: 0x%X", hr);
			return;
		}

		initializeUploadFootprints();
	}

	void D3D12Texture::initializeUploadFootprints()
	{
		if (_desc._sampleCount != 1)
			return;

		const uint32 arraySize = _desc._dimension == EResourceDimension::Texture3D ? 1 : _desc._depthOrArraySize;
		const uint32 subresourceCount = arraySize * _desc._mipLevels;
		Vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> layouts;
		Vector<UINT> rowCounts;
		Vector<UINT64> rowSizes;
		layouts.resize(subresourceCount);
		rowCounts.resize(subresourceCount);
		rowSizes.resize(subresourceCount);

		uint64 totalSize = 0;

		const D3D12_RESOURCE_DESC desc = _resource->GetDesc();
		_device->GetCopyableFootprints(&desc, 0, subresourceCount, 0,
			layouts.data(), rowCounts.data(), rowSizes.data(), &totalSize);

		if (totalSize == UINT64_MAX || totalSize == 0)
			return;

		_uploadFootprints.resize(subresourceCount);
		for (uint32 index = 0; index < subresourceCount; ++index)
		{
			_uploadFootprints[index] = D3D12RhiConverter::toRhiTextureFootprint(
				layouts[index], rowCounts[index], rowSizes[index]);
		}
		_uploadSizeInBytes = totalSize;
	}
}
