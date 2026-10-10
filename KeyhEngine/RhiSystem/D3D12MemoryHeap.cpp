#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12MemoryHeap.h"
#include "D3D12Buffer.h"
#include "D3D12Texture.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	static D3D12_HEAP_FLAGS toD3D12HeapFlags(const RhiHeapDesc& desc)
	{
		D3D12_HEAP_FLAGS flags = D3D12_HEAP_FLAG_NONE;
		InfoList infoList = D3D12HeapFlagInfo::getInfoList(desc._heapFlags);
		for (uint32 idx = 0; idx < infoList._count; ++idx)
		{
			const D3D12HeapFlagInfo* heapFlagInfo = infoList._items[idx];
			if (heapFlagInfo != nullptr)
			{
				flags |= heapFlagInfo->_flag;
			}
		}
		return flags;
	}

	static D3D12_HEAP_DESC toD3D12HeapDesc(const RhiHeapDesc& desc)
	{
		D3D12_HEAP_DESC d3dDesc{};

		const D3D12HeapTypeInfo& typeInfo = D3D12HeapTypeInfo::getInfo(desc._heapType);

		d3dDesc.SizeInBytes = desc._size;
		d3dDesc.Alignment = 0;
		d3dDesc.Properties.Type = typeInfo._heapType;
		d3dDesc.Properties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_UNKNOWN;
		d3dDesc.Properties.MemoryPoolPreference = D3D12_MEMORY_POOL_UNKNOWN;
		d3dDesc.Properties.CreationNodeMask = 1;
		d3dDesc.Properties.VisibleNodeMask = 1;
		d3dDesc.Flags = toD3D12HeapFlags(desc);
		return d3dDesc;
	}

	D3D12MemoryHeap::D3D12MemoryHeap(D3D12Device* device, const RhiHeapDesc& desc)
		: _device(device)
		, IRhiMemoryHeap(desc)
	{
		ID3D12Device* d3d12Device = _device->getNativeDevice();
        D3D12_HEAP_DESC heapDesc = toD3D12HeapDesc(desc); 
        d3d12Device->CreateHeap(&heapDesc, IID_PPV_ARGS(&_heap));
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
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		const D3D12_RESOURCE_DESC resourceDesc = toD3D12ResourceDesc(desc);
		if (!getAllocationRange(_device, resourceDesc, _offset, _desc._size, alignedOffset, allocationSize)) return {};
		Ptr<IRhiBuffer> buffer = createPlacedBuffer(desc, alignedOffset);
		if (buffer != nullptr) _offset = alignedOffset + allocationSize;
		return buffer;
	}

	Ptr<IRhiBuffer> D3D12MemoryHeap::createPlacedBuffer(const RhiBufferDesc& desc, uint32 offset)
	{
		const D3D12_RESOURCE_DESC resourceDesc = toD3D12ResourceDesc(desc);
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		if (!getAllocationRange(_device, resourceDesc, offset, _desc._size, alignedOffset, allocationSize)) return {};
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		const HRESULT hr = _device->getNativeDevice()->CreatePlacedResource(_heap.Get(), alignedOffset, &resourceDesc, toD3D12ResourceStates(desc), nullptr, IID_PPV_ARGS(&resource));
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create placed buffer resource. HRESULT: 0x%X", hr);
			return {};
		}
		return makePtr<IRhiBuffer, D3D12Buffer>(desc, keyh::move(resource));
	}

	Ptr<IRhiTexture> D3D12MemoryHeap::createTexture(const RhiTextureDesc& desc)
	{
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		const D3D12_RESOURCE_DESC resourceDesc = toD3D12ResourceDesc(desc);
		if (!getAllocationRange(_device, resourceDesc, _offset, _desc._size, alignedOffset, allocationSize)) return {};
		Ptr<IRhiTexture> texture = createPlacedTexture(desc, alignedOffset);
		if (texture != nullptr) _offset = alignedOffset + allocationSize;
		return texture;
	}

	Ptr<IRhiTexture> D3D12MemoryHeap::createPlacedTexture(const RhiTextureDesc& desc, uint32 offset)
	{
		const D3D12_RESOURCE_DESC resourceDesc = toD3D12ResourceDesc(desc);
		uint32 alignedOffset = 0;
		uint32 allocationSize = 0;
		if (!getAllocationRange(_device, resourceDesc, offset, _desc._size, alignedOffset, allocationSize)) return {};
		Microsoft::WRL::ComPtr<ID3D12Resource> resource;
		const HRESULT result = _device->getNativeDevice()->CreatePlacedResource(_heap.Get(), alignedOffset, &resourceDesc, toD3D12ResourceStates(desc), nullptr, IID_PPV_ARGS(&resource));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create placed texture resource. HRESULT: 0x%X", result);
			return {};
		}
		return makePtr<IRhiTexture, D3D12Texture>(desc, keyh::move(resource));
	}
}


