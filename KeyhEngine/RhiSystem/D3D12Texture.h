#pragma once
#include "IRhiTexture.h"

namespace keyh
{
	class D3D12Texture : public IRhiTexture
	{
	public:
		D3D12Texture(ID3D12Device* device, const RhiTextureDesc& desc);
		D3D12Texture(const RhiTextureDesc& desc, Microsoft::WRL::ComPtr<ID3D12Resource> resource);
		~D3D12Texture() override = default;

	private:
		virtual void initializeUploadFootprints() override;

	public:
		inline ID3D12Resource* getNativeResource() const { return _resource.Get(); }
		inline bool isValid() const { return _resource != nullptr; }

	private:
		ID3D12Device*							_device = nullptr;
		Microsoft::WRL::ComPtr<ID3D12Resource>	_resource;
	};
}
