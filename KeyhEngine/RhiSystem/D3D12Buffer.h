#pragma once
#include "IRhiBuffer.h"

namespace keyh
{
	class D3D12Buffer : public IRhiBuffer
	{
	public:
		D3D12Buffer(
			ID3D12Device* device
			, const RhiBufferDesc& desc
			, EHeapType heapType
		);
		D3D12Buffer(
			Microsoft::WRL::ComPtr<ID3D12Resource> resource
			, const RhiBufferDesc& desc
			, EHeapType heapType
		);
		virtual ~D3D12Buffer() override = default;

	public:
		virtual void* map() override;
		virtual void unmap() override;

	public:
		inline ID3D12Resource* getNativeResource() const { return _resource.Get(); }
		virtual bool isValid() const override { return _resource != nullptr; }

	private:
		Microsoft::WRL::ComPtr<ID3D12Resource> _resource;
	};
}
