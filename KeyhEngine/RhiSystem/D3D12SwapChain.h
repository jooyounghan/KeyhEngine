#pragma once
#include "IRhiSwapChain.h"

namespace keyh
{
	class D3D12Device;

	class D3D12SwapChain : public IRhiSwapChain
	{
	public:
		D3D12SwapChain(const RHISwapChainDesc& desc, D3D12Device* device, IRhiCommandQueue* presentQueue);
		virtual ~D3D12SwapChain() override = default;

	public:
		virtual void			present() override;
		virtual void			resize(uint32 width, uint32 height) override;
		virtual IRhiTexture*	getBackBuffer(uint32 index) override;
		virtual RhiCpuDescriptorHandle getBackBufferRenderTargetView(uint32 index) override;

	public:
		virtual uint32 getCurrentBackBufferIndex() const override { return _swapChain != nullptr ? _swapChain->GetCurrentBackBufferIndex() : 0; }
		bool isValid() const { return _swapChain != nullptr && _rtvHeap != nullptr && _backBuffers.size() == _desc._bufferCount; }

	private:
		Microsoft::WRL::ComPtr<IDXGISwapChain3>	_swapChain;
		Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> _rtvHeap;
		Microsoft::WRL::ComPtr<ID3D12Device> _device;
		OwnerVector<IRhiTexture>				_backBuffers;
		uint32 _rtvDescriptorSize = 0;

		bool initialize(D3D12Device* device, IRhiCommandQueue* presentQueue);
	};
}
