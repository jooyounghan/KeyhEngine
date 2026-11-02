#include "RhiSystemPch.h"
#include "D3D12SwapChain.h"
#include "D3D12CommandQueue.h"
#include "D3D12Device.h"
#include "D3D12Texture.h"
#include "D3D12RhiEnum.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	D3D12SwapChain::D3D12SwapChain(const RHISwapChainDesc& desc, D3D12Device* device, IRhiCommandQueue* presentQueue)
		: IRhiSwapChain(desc)
	{
		initialize(device, presentQueue);
	}

	bool D3D12SwapChain::initialize(D3D12Device* device, IRhiCommandQueue* presentQueue)
	{
		if (device == nullptr || device->getNativeDevice() == nullptr || _desc._windowHandle == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device and valid window handle are required to create a swap chain.");
			return false;
		}
		_device = device->getNativeDevice();
		DXGI_SWAP_CHAIN_DESC1 swapChainDesc = D3D12RhiConverter::toDXGISwapChainDesc1(_desc);

		IDXGIFactory7* factory = device->getDxgiFactory();
		if (factory == nullptr)
		{
			KEYH_ASSERT(false, "A valid DXGI factory is required to create a swap chain.");
			return false;
		}
		Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain1;
		D3D12CommandQueue* d3d12PresentQueue = static_cast<D3D12CommandQueue*>(presentQueue);
		if (d3d12PresentQueue == nullptr || d3d12PresentQueue->getNativeCommandQueue() == nullptr)
		{
			KEYH_ASSERT(false, "A valid D3D12 command queue is required to create a swap chain.");
			return false;
		}
		HRESULT hr = factory->CreateSwapChainForHwnd(
			d3d12PresentQueue->getNativeCommandQueue(),
			static_cast<HWND>(_desc._windowHandle),
			&swapChainDesc,
			nullptr,
			nullptr,
			&swapChain1
		);

		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create swap chain. HRESULT: 0x%X", hr);
			return false;
		}

		hr = swapChain1.As(&_swapChain);
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to query IDXGISwapChain3 interface. HRESULT: 0x%X", hr);
			return false;
		}

		_backBuffers.reserve(_desc._bufferCount);
		D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
		rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
		rtvHeapDesc.NumDescriptors = _desc._bufferCount;
		rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		hr = device->getNativeDevice()->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&_rtvHeap));
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create swap chain RTV descriptor heap. HRESULT: 0x%X", hr);
			return false;
		}
		_rtvDescriptorSize = device->getNativeDevice()->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = _rtvHeap->GetCPUDescriptorHandleForHeapStart();
		for (uint32 i = 0; i < _desc._bufferCount; ++i)
		{
			Microsoft::WRL::ComPtr<ID3D12Resource> backBufferResource;
			hr = _swapChain->GetBuffer(i, IID_PPV_ARGS(&backBufferResource));
			if (FAILED(hr) || backBufferResource == nullptr)
			{
				KEYH_ASSERT_ARGS(false, "Failed to get swap chain back buffer %u. HRESULT: 0x%X", i, hr);
				return false;
			}

			_backBuffers.emplace_back<D3D12Texture>(D3D12RhiConverter::toRhiTextureDesc(_desc), keyh::move(backBufferResource));
			_device->CreateRenderTargetView(
				static_cast<D3D12Texture*>(_backBuffers[i])->getNativeResource(), nullptr, rtvHandle);
			rtvHandle.ptr += _rtvDescriptorSize;
		}

		return true;
	}

	void D3D12SwapChain::present()
	{
		const UINT syncInterval = _desc._enableVSync ? 1 : 0;
		const HRESULT hr = _swapChain->Present(syncInterval, 0);
		KEYH_ASSERT_ARGS(SUCCEEDED(hr), "SwapChain Present failed. HRESULT: 0x%X", hr);
	}

	void D3D12SwapChain::resize(uint32 width, uint32 height)
	{
		_backBuffers.clear();

		_desc._width  = width;
		_desc._height = height;

		const D3D12ResourceFormatInfo& formatInfo = D3D12ResourceFormatInfo::getInfo(_desc._format);
		HRESULT hr = _swapChain->ResizeBuffers(_desc._bufferCount, width, height, formatInfo._format, 0);
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "SwapChain ResizeBuffers failed. HRESULT: 0x%X", hr);
			return;
		}

		_backBuffers.reserve(_desc._bufferCount);
		D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = _rtvHeap->GetCPUDescriptorHandleForHeapStart();
		for (uint32 i = 0; i < _desc._bufferCount; ++i)
		{
			Microsoft::WRL::ComPtr<ID3D12Resource> backBufferResource;
			hr = _swapChain->GetBuffer(i, IID_PPV_ARGS(&backBufferResource));
			if (FAILED(hr) || backBufferResource == nullptr)
			{
				KEYH_ASSERT_ARGS(false, "Failed to get swap chain back buffer %u after resize. HRESULT: 0x%X", i, hr);
				return;
			}

			_backBuffers.emplace_back<D3D12Texture>(D3D12RhiConverter::toRhiTextureDesc(_desc), keyh::move(backBufferResource));
			_device->CreateRenderTargetView(
				static_cast<D3D12Texture*>(_backBuffers[i])->getNativeResource(), nullptr, rtvHandle);
			rtvHandle.ptr += _rtvDescriptorSize;
		}
	}

	IRhiTexture* D3D12SwapChain::getBackBuffer(uint32 index)
	{
		KEYH_ASSERT(index < _backBuffers.size(), "Back buffer index out of range.");
		return _backBuffers[index];
	}

	RhiCpuDescriptorHandle D3D12SwapChain::getBackBufferRenderTargetView(uint32 index)
	{
		KEYH_ASSERT(index < _backBuffers.size(), "Back buffer render target view index out of range.");
		RhiCpuDescriptorHandle handle;
		if (index >= _backBuffers.size() || _rtvHeap == nullptr)
			return handle;
		handle.ptr = _rtvHeap->GetCPUDescriptorHandleForHeapStart().ptr + static_cast<SIZE_T>(index) * _rtvDescriptorSize;
		return handle;
	}
}

