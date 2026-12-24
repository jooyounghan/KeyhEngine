#include "RhiSystemPch.h"
#include "D3D12Device.h"

#include "D3D12RhiEnum.h"
#include "D3D12RhiConvert.h"

#include "D3D12SwapChain.h"
#include "D3D12CommandQueue.h"
#include "D3D12CommandPool.h"
#include "D3D12Buffer.h"
#include "D3D12BufferBindlessHandle.h"
#include "D3D12Texture.h"
#include "D3D12TextureBindlessHandle.h"
#include "D3D12Sampler.h"
#include "D3D12Fence.h"
#include "D3D12PipelineObject.h"
#include "D3D12GlobalResourceHeap.h"
#include "D3D12RootSignatureManager.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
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

		KEYH_STATIC_ASSERT(sizeof(RhiIndirectDispatchArguments) == sizeof(D3D12_DISPATCH_ARGUMENTS), "RHI indirect dispatch arguments must match D3D12.");
		D3D12_INDIRECT_ARGUMENT_DESC argumentDesc = {};
		argumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DISPATCH;
		D3D12_COMMAND_SIGNATURE_DESC signatureDesc = {};
		signatureDesc.ByteStride = sizeof(RhiIndirectDispatchArguments);
		signatureDesc.NumArgumentDescs = 1;
		signatureDesc.pArgumentDescs = &argumentDesc;
		hr = _device->CreateCommandSignature(&signatureDesc, nullptr, IID_PPV_ARGS(&_dispatchSignature));
		if (FAILED(hr))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create the D3D12 dispatch command signature during device initialization. HRESULT: 0x%X", hr);
			return false;
		}

		_rootSignatureManager = makePtr<D3D12RootSignatureManager>(_device.Get());
		KEYH_ASSERT(_rootSignatureManager != nullptr, "D3D12 device initialization requires a root signature manager.");

		_cbvSrvUavHeap = makePtr<D3D12GlobalResourceHeap>(_device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		_samplerHeap = makePtr<D3D12GlobalResourceHeap>(_device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 256);
		if (_cbvSrvUavHeap == nullptr || _samplerHeap == nullptr
			|| _cbvSrvUavHeap->isValid() == false || _samplerHeap->isValid() == false)
			return false;

		return true;
	}

	D3D12Device::D3D12Device(Microsoft::WRL::ComPtr<IDXGIAdapter4> adapter)
		: _adapter(adapter)
	{
		if (_adapter == nullptr)
		{
			KEYH_ASSERT(false, "A valid DXGI adapter is required to retrieve its factory.");
			return;
		}

		const HRESULT result = _adapter->GetParent(IID_PPV_ARGS(&_factory));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to retrieve DXGI factory from adapter. HRESULT: 0x%X", result);
		}
	}

	ID3D12CommandSignature* D3D12Device::getOrCreateDrawIndexedSignature(uint32 argumentStrideInBytes)
	{
		KEYH_STATIC_ASSERT(sizeof(RhiIndirectDrawIndexedArguments) == sizeof(D3D12_DRAW_INDEXED_ARGUMENTS), "RHI indexed draw arguments must match D3D12.");

		HashMap<uint32, Microsoft::WRL::ComPtr<ID3D12CommandSignature>>::FindResult findResult = _drawIndexedSignatures.find(argumentStrideInBytes);
		if (findResult.isFound())
			return findResult.value()->Get();

		D3D12_INDIRECT_ARGUMENT_DESC argumentDesc = {};
		argumentDesc.Type = D3D12_INDIRECT_ARGUMENT_TYPE_DRAW_INDEXED;

		D3D12_COMMAND_SIGNATURE_DESC signatureDesc = {};
		signatureDesc.ByteStride = argumentStrideInBytes;
		signatureDesc.NumArgumentDescs = 1;
		signatureDesc.pArgumentDescs = &argumentDesc;

		Microsoft::WRL::ComPtr<ID3D12CommandSignature> signature;
		const HRESULT result = _device->CreateCommandSignature(&signatureDesc, nullptr, IID_PPV_ARGS(&signature));
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create the D3D12 indexed draw command signature. HRESULT: 0x%X", result);
			return nullptr;
		}

		ID3D12CommandSignature* nativeSignature = signature.Get();
		_drawIndexedSignatures.insert(argumentStrideInBytes, keyh::move(signature));
		return nativeSignature;
	}

	D3D12Device::~D3D12Device()
	{}

	Ptr<IRhiCommandQueue> D3D12Device::createCommandQueue(ECommandQueueType commandQueueType)
	{
		KEYH_ASSERT_DEV(static_cast<uint8>(commandQueueType) < static_cast<uint8>(ECommandQueueType::Count),
			"A valid command queue type is required.");
		Ptr<IRhiCommandQueue> commandQueue = makePtr<IRhiCommandQueue, D3D12CommandQueue>(_device.Get(), commandQueueType);
		D3D12CommandQueue* d3d12CommandQueue = static_cast<D3D12CommandQueue*>(commandQueue.get());
		if (d3d12CommandQueue == nullptr || d3d12CommandQueue->isValid() == false)
			return nullptr;
		return commandQueue;
	}

	Ptr<IRhiCommandPool> D3D12Device::createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount)
	{
		KEYH_ASSERT_DEV(static_cast<uint8>(commandQueueType) < static_cast<uint8>(ECommandQueueType::Count),
			"A valid command queue type is required.");
		if (commandListCount == 0)
		{
			KEYH_ASSERT(false, "Command pool creation requires a nonzero command list count.");
			return nullptr;
		}

		Ptr<IRhiCommandPool> commandPool = makePtr<IRhiCommandPool, D3D12CommandPool>(
			this
			, _cbvSrvUavHeap.get()
			, _samplerHeap.get()
			, commandQueueType
			, commandListCount
		);

		D3D12CommandPool* d3d12CommandPool = static_cast<D3D12CommandPool*>(commandPool.get());
		if (d3d12CommandPool == nullptr || d3d12CommandPool->isValid() == false)
			return nullptr;
		return commandPool;
	}

	Ptr<IRhiSwapChain> D3D12Device::createSwapChain(const RHISwapChainDesc& desc, IRhiCommandQueue* presentQueue)
	{
		Ptr<IRhiSwapChain> swapChain = makePtr<IRhiSwapChain, D3D12SwapChain>(_device.Get(), _factory.Get(), desc, presentQueue);
		D3D12SwapChain* d3d12SwapChain = static_cast<D3D12SwapChain*>(swapChain.get());
		if (d3d12SwapChain == nullptr || d3d12SwapChain->isValid() == false)
			return nullptr;
		return swapChain;
	}

	Ptr<IRhiBuffer> D3D12Device::createBuffer(const RhiBufferDesc& desc, EHeapType heapType)
	{
		if (static_cast<uint8>(heapType) >= static_cast<uint8>(EHeapType::Count))
		{
			KEYH_ASSERT(false, "Buffer creation requires a valid heap type.");
			return nullptr;
		}

		Ptr<IRhiBuffer> buffer = makePtr<IRhiBuffer, D3D12Buffer>(_device.Get(), desc, heapType);
		D3D12Buffer* d3d12Buffer = static_cast<D3D12Buffer*>(buffer.get());
		if (d3d12Buffer == nullptr || d3d12Buffer->isValid() == false)
			return nullptr;
		return buffer;
	}

	Ptr<IRhiBindlessHandle> D3D12Device::createBufferBindlessHandle(IRhiBuffer* buffer)
	{
		D3D12Buffer* d3d12Buffer = static_cast<D3D12Buffer*>(buffer);
		Ptr<IRhiBindlessHandle> bufferView = makePtr<IRhiBindlessHandle, D3D12BufferBindlessHandle>(
			_device.Get(), _cbvSrvUavHeap.get(), d3d12Buffer
		);

		return bufferView;
	}

	Ptr<IRhiTexture> D3D12Device::createTexture(const RhiTextureDesc& desc)
	{
		Ptr<IRhiTexture> texture = makePtr<IRhiTexture, D3D12Texture>(_device.Get(), desc);
		D3D12Texture* d3d12Texture = static_cast<D3D12Texture*>(texture.get());
		if (d3d12Texture == nullptr || d3d12Texture->isValid() == false)
			return nullptr;
		return texture;
	}

	Ptr<IRhiBindlessHandle> D3D12Device::createTextureBindlessHandle(IRhiTexture* texture, bool isCubeMap)
	{
		D3D12Texture* d3d12Texture = static_cast<D3D12Texture*>(texture);
		Ptr<IRhiBindlessHandle> textureView = makePtr<IRhiBindlessHandle, D3D12TextureBindlessHandle>(
			_device.Get(), _cbvSrvUavHeap.get(), d3d12Texture, isCubeMap
		);
		return textureView;
	}

	Ptr<IRhiSampler> D3D12Device::createSampler(const RhiSamplerDesc& desc)
	{
		Ptr<IRhiSampler> sampler = makePtr<IRhiSampler, D3D12Sampler>(_device.Get(), _samplerHeap.get(), desc);
		D3D12Sampler* d3d12Sampler = static_cast<D3D12Sampler*>(sampler.get());
		if (d3d12Sampler == nullptr || d3d12Sampler->isValid() == false)
			return nullptr;
		return sampler;
	}

	Ptr<IRhiFence> D3D12Device::createFence(const RhiFenceDesc& desc)
	{
		Ptr<IRhiFence> fence = makePtr<IRhiFence, D3D12Fence>(_device.Get(), desc);
		D3D12Fence* d3d12Fence = static_cast<D3D12Fence*>(fence.get());
		if (d3d12Fence == nullptr || d3d12Fence->isValid() == false)
			return nullptr;
		return fence;
	}

	Ptr<IRhiPipelineObject> D3D12Device::createGraphicsPipeline(
		const PipelineTemplate& pipelineTemplate
		, const ShaderCache& shaderCache
		, const RhiPipelineResourceLayout& pipelineResourceLayout
		, const RhiRasterizerState& rasterizerState
		, const RhiBlendState& blendState
		, const RhiDepthStencilState& depthStencilState
		, const RhiInputLayoutState& inputLayoutState
		, const RhiRenderTargetState& renderTargetState
	)
	{
		ERhiPipelineType pipelineType = pipelineTemplate.getType();
		KEYH_ASSERT_DEV(pipelineType == ERhiPipelineType::Graphics, "A graphics pipeline template is required.");


		ID3D12RootSignature* rootSignature = _rootSignatureManager->getOrCreateRootSignature(
			pipelineTemplate.getPipelineResourceLayoutName()
			, pipelineResourceLayout
		);

		if (rootSignature == nullptr)
		{
			KEYH_ASSERT_DEV(false, "Failed to create root signature for pipeline.");
			return nullptr;
		}

		D3D12GraphicsPipelineStateDesc pipelineStateDesc = {};

		D3D12RhiConverter::toD3D12GraphicsPipelineStateDesc(
			&shaderCache
			, rootSignature
			, pipelineTemplate.getPrimitiveTopologyType()
			, rasterizerState
			, blendState
			, depthStencilState
			, inputLayoutState
			, renderTargetState
			, pipelineStateDesc
		);

		Microsoft::WRL::ComPtr<ID3D12PipelineState> nativePipelineState;
		const HRESULT result = _device->CreateGraphicsPipelineState(
			&pipelineStateDesc._desc,
			IID_PPV_ARGS(&nativePipelineState)
		);
		if (FAILED(result))
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 graphics pipeline state. HRESULT: 0x%X", result);
			return nullptr;
		}

		return makePtr<IRhiPipelineObject, D3D12PipelineObject>(
			pipelineType
			, shaderCache
			, &pipelineResourceLayout
			, rootSignature
			, keyh::move(nativePipelineState)
		);
	}
	Ptr<IRhiPipelineObject> D3D12Device::createComputePipeline(
		const PipelineTemplate& pipelineTemplate
		, const ShaderCache& shaderCache
		, const RhiPipelineResourceLayout& pipelineResourceLayout
	)
	{
		ERhiPipelineType pipelineType = pipelineTemplate.getType();
		KEYH_ASSERT_DEV(pipelineType == ERhiPipelineType::Compute, "A compute pipeline template is required.");
		
		ID3D12RootSignature* rootSignature = _rootSignatureManager->getOrCreateRootSignature(
			pipelineTemplate.getPipelineResourceLayoutName()
			, pipelineResourceLayout
		);
		
		if (rootSignature == nullptr)
			return nullptr;

		D3D12_COMPUTE_PIPELINE_STATE_DESC desc = D3D12RhiConverter::toD3D12ComputePipelineStateDesc(
			&shaderCache,
			rootSignature
		);

		Microsoft::WRL::ComPtr<ID3D12PipelineState> nativePipelineState;
		const HRESULT result = _device->CreateComputePipelineState(
			&desc,
			IID_PPV_ARGS(&nativePipelineState)
		);
		if (FAILED(result) || nativePipelineState == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 compute pipeline state. HRESULT: 0x%X", result);
			return nullptr;
		}

		return makePtr<IRhiPipelineObject, D3D12PipelineObject>(
			pipelineType
			, shaderCache
			, &pipelineResourceLayout
			, rootSignature
			, keyh::move(nativePipelineState)
		);
	}

	void D3D12Device::allocateMemoryHeap()
	{}

}



