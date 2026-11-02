#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12MemoryHeap.h"
#include "D3D12Buffer.h"
#include "D3D12Texture.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	D3D12MemoryHeap::D3D12MemoryHeap(D3D12Device* device, const RhiHeapDesc& desc)
		: _device(device)
		, IRhiMemoryHeap(desc)
	{
		if (_device == nullptr || _device->getNativeDevice() == nullptr || desc._size == 0
			|| static_cast<uint8>(desc._heapType) >= static_cast<uint8>(EHeapType::Count))
		{
			KEYH_ASSERT(false, "An initialized D3D12 device, valid heap type, and nonzero memory heap size are required.");
			return;
		}

		ID3D12Device* d3d12Device = _device->getNativeDevice();
        D3D12_HEAP_DESC heapDesc = D3D12RhiConverter::toD3D12HeapDesc(desc);
		const HRESULT result = d3d12Device->CreateHeap(&heapDesc, IID_PPV_ARGS(&_heap));
		if (FAILED(result))
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 memory heap. HRESULT: 0x%X", result);
	}

	static bool getAllocationRange(D3D12Device* device, const D3D12_RESOURCE_DESC& resourceDesc, uint32 offset, uint32 heapSize, uint32& alignedOffset, uint32& allocationSize)
	{
		const D3D12_RESOURCE_ALLOCATION_INFO allocationInfo = device->getNativeDevice()->GetResourceAllocationInfo(0, 1, &resourceDesc);
		if (allocationInfo.SizeInBytes == UINT64_MAX || allocationInfo.Alignment == 0 || allocationInfo.SizeInBytes > UINT32_MAX)
		{
			KEYH_ASSERT(false, "D3D12 returned invalid allocation information for a placed resource.");
			return false;
		}

		const uint64 alignedOffset64 = (static_cast<uint64>(offset) + allocationInfo.Alignment - 1) & ~(allocationInfo.Alignment - 1);
		const uint64 allocationEnd = alignedOffset64 + allocationInfo.SizeInBytes;
		if (allocationEnd > heapSize || alignedOffset64 > UINT32_MAX)
		{
			KEYH_ASSERT(false, "Not enough aligned memory remains in the D3D12 heap for the placed resource.");
			return false;
		}
		alignedOffset = static_cast<uint32>(alignedOffset64);
		allocationSize = static_cast<uint32>(allocationInfo.SizeInBytes);
		return true;
	}

	Ptr<IRhiBuffer> D3D12MemoryHeap::createBuffer(const RhiBufferDesc& desc)
	{
		if (_heap == nullptr || _device == nullptr)
			return {};

		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		if (!getAllocationRange(_device, resourceDesc, _offset, _desc._size, alignedOffset, allocationSize)) return {};
		Ptr<IRhiBuffer> buffer = createPlacedBuffer(desc, alignedOffset);
		if (buffer != nullptr) _offset = alignedOffset + allocationSize;
		return buffer;
	}

	Ptr<IRhiBuffer> D3D12MemoryHeap::createPlacedBuffer(const RhiBufferDesc& desc, uint32 offset)
	{
		if (_heap == nullptr || _device == nullptr)
			return {};

		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		if (!getAllocationRange(_device, resourceDesc, offset, _desc._size, alignedOffset, allocationSize)) return {};
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		const HRESULT hr = _device->getNativeDevice()->CreatePlacedResource(
			_heap.Get()
			, alignedOffset
			, &resourceDesc
			, D3D12RhiConverter::toD3D12InitialBufferState(desc, _desc._heapType)
			, nullptr
			, IID_PPV_ARGS(&resource)
		);

		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create placed buffer resource. HRESULT: 0x%X", hr);
			return {};
		}
		return makePtr<IRhiBuffer, D3D12Buffer>(desc, keyh::move(resource), _desc._heapType);
	}

	Ptr<IRhiTexture> D3D12MemoryHeap::createTexture(const RhiTextureDesc& desc)
	{
		if (_heap == nullptr || _device == nullptr)
			return {};

		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		if (!getAllocationRange(_device, resourceDesc, _offset, _desc._size, alignedOffset, allocationSize)) return {};
		Ptr<IRhiTexture> texture = createPlacedTexture(desc, alignedOffset);
		if (texture != nullptr) _offset = alignedOffset + allocationSize;
		return texture;
	}

	Ptr<IRhiTexture> D3D12MemoryHeap::createPlacedTexture(const RhiTextureDesc& desc, uint32 offset)
	{
		if (_heap == nullptr || _device == nullptr)
			return {};

		const D3D12_RESOURCE_DESC resourceDesc = D3D12RhiConverter::toD3D12ResourceDesc(desc);
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		if (!getAllocationRange(_device, resourceDesc, offset, _desc._size, alignedOffset, allocationSize)) return {};
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		const HRESULT result = _device->getNativeDevice()->CreatePlacedResource(
			_heap.Get()
			, alignedOffset
			, &resourceDesc
			, D3D12RhiConverter::toD3D12ResourceStates(desc._resourceStateFlags)
			, nullptr
			, IID_PPV_ARGS(&resource)
		);
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create placed texture resource. HRESULT: 0x%X", result);
			return {};
		}
		return makePtr<IRhiTexture, D3D12Texture>(desc, keyh::move(resource));
	}
}


