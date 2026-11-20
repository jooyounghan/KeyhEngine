#include "RhiSystemPch.h"
#include "D3D12TextureBindlessHandle.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	D3D12TextureBindlessHandle::D3D12TextureBindlessHandle(
		ID3D12Device* device
		, D3D12GlobalResourceHeap* descriptorHeap
		, D3D12Texture* texture
		, bool isCubeMap
	)
		: IRhiBindlessHandle()
		, _descriptorHeap(descriptorHeap)
	{
		static constexpr uint32 kCubeFaceCount = 6;
		if (device == nullptr || descriptorHeap == nullptr || texture == nullptr)
		{
			KEYH_ASSERT(false, "Texture SRV creation requires an initialized device, descriptor heap, and texture.");
			return;
		}

		const RhiTextureDesc& desc = texture->getDesc();

		if (desc._format <= EResourceFormat::Unknown || desc._format >= EResourceFormat::Count
			|| desc._format == EResourceFormat::D32_Float || desc._depthOrArraySize == 0
			|| (static_cast<uint32>(desc._resourceFlags) & static_cast<uint32>(EResourceFlag::DenyShaderResource)) != 0
			|| (desc._dimension != EResourceDimension::Texture1D && desc._dimension != EResourceDimension::Texture2D
				&& desc._dimension != EResourceDimension::Texture3D)
			|| (desc._dimension != EResourceDimension::Texture2D && desc._sampleCount > 1)
			|| (isCubeMap && (desc._dimension != EResourceDimension::Texture2D || desc._sampleCount > 1
				|| desc._width != desc._height || desc._depthOrArraySize % kCubeFaceCount != 0)))
		{
			KEYH_ASSERT(false, "Texture SRVs require a shader-readable color format and a compatible texture or cube dimension.");
			return;
		}

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle;
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle;
		if (descriptorHeap->allocate(cpuHandle, gpuHandle, _descriptorIndex) == false)
		{
			KEYH_ASSERT(false, "Failed to allocate a descriptor from the resource heap.");
			descriptorHeap->free(_descriptorIndex);
		}

		ID3D12Resource* resource = texture->getNativeResource();
		const D3D12_SHADER_RESOURCE_VIEW_DESC viewDesc = D3D12RhiConverter::toD3D12TextureSrvDesc(desc, isCubeMap);
		device->CreateShaderResourceView(resource, &viewDesc, cpuHandle);
	}

	D3D12TextureBindlessHandle::~D3D12TextureBindlessHandle()
	{
		if (_descriptorHeap != nullptr && _descriptorIndex != kInvalidUint32)
			_descriptorHeap->free(_descriptorIndex);
	}
}
