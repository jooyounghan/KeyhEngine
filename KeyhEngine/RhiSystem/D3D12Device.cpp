#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12SwapChain.h"
#include "D3D12CommandQueue.h"
#include "D3D12CommandPool.h"
#include "D3D12Buffer.h"
#include "D3D12Texture.h"
#include "D3D12Sampler.h"
#include "D3D12Fence.h"
#include "D3D12PipelineObject.h"
#include "D3D12GlobalResourceHeap.h"

namespace keyh
{
	IDXGIFactory7* D3D12Device::getDxgiFactory() const
	{
		if (!_factory)
		{
			_adapter->GetParent(IID_PPV_ARGS(&_factory));
		}
		return _factory.Get();
	}

	bool D3D12Device::initialize()
	{
		constexpr D3D_FEATURE_LEVEL featureLevels[] = {
				D3D_FEATURE_LEVEL_12_2,
				D3D_FEATURE_LEVEL_12_1,
				D3D_FEATURE_LEVEL_12_0
		};
		HRESULT hr;
		bool isDeviceCreated = false;
		for (const D3D_FEATURE_LEVEL featureLevel : featureLevels)
		{
			hr = D3D12CreateDevice(_adapter.Get(), featureLevel, IID_PPV_ARGS(&_device));
			if (SUCCEEDED(hr))
			{
				isDeviceCreated = true;
				break;
			}
		}

		if (isDeviceCreated == false)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 device. HRESULT: 0x%X", hr);
			return false;
		}

		_cbvSrvUavHeap = makePtr<D3D12GlobalResourceHeap>(this, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		_samplerHeap = makePtr<D3D12GlobalResourceHeap>(this, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 256);
		
		return true;
	}
	
	D3D12Device::D3D12Device(Microsoft::WRL::ComPtr<IDXGIAdapter4> adapter)
		: _adapter(adapter)
	{

	}


	void D3D12Device::allocateMemoryHeap()
	{}
	Ptr<IRhiCommandQueue> D3D12Device::createCommandQueue(ECommandQueueType commandQueueType)
	{
		return makePtr<D3D12CommandQueue>(this, commandQueueType);
	}

	Ptr<IRhiCommandPool> D3D12Device::createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount)
	{
		if (_device == nullptr || commandListCount == 0)
		{
			KEYH_ASSERT(false, "D3D12 device must be initialized and command list count must be nonzero before creating a command pool.");
			return {};
		}

		return makePtr<D3D12CommandPool>(this, commandQueueType, commandListCount);
	}
	
	Ptr<IRhiSwapChain> D3D12Device::createSwapChain(const RHISwapChainDesc& desc, IRhiCommandQueue* presentQueue)
	{
		Ptr<IRhiSwapChain> swapChain = makePtr<IRhiSwapChain, D3D12SwapChain>(desc, this, presentQueue);
		D3D12SwapChain* d3d12SwapChain = static_cast<D3D12SwapChain*>(swapChain.get());
		if (d3d12SwapChain->isValid() == false)
			return {};
		return swapChain;
	}
	
	Ptr<IRhiBuffer> D3D12Device::createBuffer(const RhiBufferDesc& desc)
	{
		return makePtr<D3D12Buffer>(this, desc);
	}
	
	Ptr<IRhiTexture> D3D12Device::createTexture(const RhiTextureDesc& desc)
	{
		return makePtr<D3D12Texture>(this, desc);
	}
	
	Ptr<IRhiSampler> D3D12Device::createSampler(const RhiStaticSamplerDesc& desc)
	{
		return makePtr<D3D12Sampler>(this, desc);
	}
	
	Ptr<IRhiFence> D3D12Device::createFence(const RhiFenceDesc& desc)
	{
		return makePtr<D3D12Fence>(this, desc);
	}
	
	Ptr<IRhiPipelineObject> D3D12Device::createPipeline(const PipelineTemplate* pipelineTemplate, const ShaderCache* shaderCache)
	{
		KEYH_ASSERT_DEV(pipelineTemplate != nullptr, "A pipeline template is required to create a pipeline object.");
		KEYH_ASSERT_DEV(shaderCache != nullptr, "A shader cache is required to create a pipeline object.");
		if (pipelineTemplate == nullptr || shaderCache == nullptr)
			return {};
		Ptr<IRhiPipelineObject> pipeline = makePtr<IRhiPipelineObject, D3D12PipelineObject>(this, pipelineTemplate, shaderCache);
		if (pipeline->isValid() == false)
			return {};
		return pipeline;
	}
}



