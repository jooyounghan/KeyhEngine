#include "RhiSystemPch.h"
#include "D3D12Device.h"

#include "D3D12RhiEnum.h"
#include "D3D12RhiConvert.h"

#include "D3D12SwapChain.h"
#include "D3D12CommandQueue.h"
#include "D3D12CommandPool.h"
#include "D3D12Buffer.h"
#include "D3D12BufferView.h"
#include "D3D12Texture.h"
#include "D3D12Sampler.h"
#include "D3D12Fence.h"
#include "D3D12PipelineObject.h"
#include "D3D12GlobalResourceHeap.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	bool D3D12Device::createRootSignature(
		const RhiPipelineResourceLayout& layout,
		Microsoft::WRL::ComPtr<ID3D12RootSignature>& rootSignature)
	{
		Vector<D3D12_DESCRIPTOR_RANGE1> resourceRanges;
		Vector<D3D12_DESCRIPTOR_RANGE1> samplerRanges;
		for (const RhiPipelineResourceBinding& binding : layout.getBindings())
		{
			D3D12_DESCRIPTOR_RANGE_TYPE rangeType = D3D12RhiConverter::toD3D12DescriptorRangeType(binding._descriptorType);
			if (binding._bindCount == 0)
			{
				KEYH_ASSERT(false, "Shader resource layout contains an unsupported descriptor type or zero descriptor count.");
				return false;
			}

			Vector<D3D12_DESCRIPTOR_RANGE1>& ranges = rangeType == D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER
				? samplerRanges : resourceRanges;
			bool isDuplicate = false;
			for (const D3D12_DESCRIPTOR_RANGE1& existingRange : ranges)
			{
				if (existingRange.RangeType == rangeType
					&& existingRange.BaseShaderRegister == binding._shaderRegister
					&& existingRange.RegisterSpace == binding._registerSpace)
				{
					if (existingRange.NumDescriptors != binding._bindCount)
					{
						KEYH_ASSERT(false, "Duplicate shader bindings must use the same descriptor count.");
						return false;
					}
					isDuplicate = true;
					break;
				}
			}
			if (isDuplicate)
				continue;

			D3D12_DESCRIPTOR_RANGE1 range = {};
			range.RangeType = rangeType;
			range.NumDescriptors = binding._bindCount;
			range.BaseShaderRegister = binding._shaderRegister;
			range.RegisterSpace = binding._registerSpace;
			range.Flags = D3D12_DESCRIPTOR_RANGE_FLAG_NONE;
			range.OffsetInDescriptorsFromTableStart = D3D12_DESCRIPTOR_RANGE_OFFSET_APPEND;
			ranges.push_back(range);
		}

		Vector<D3D12_ROOT_PARAMETER1> rootParameters;
		rootParameters.reserve(2 + layout.getPushConstantRanges().size());
		if (resourceRanges.empty() == false)
		{
			D3D12_ROOT_PARAMETER1 parameter = {};
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			parameter.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(resourceRanges.size());
			parameter.DescriptorTable.pDescriptorRanges = resourceRanges.data();
			parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters.push_back(parameter);
		}
		if (samplerRanges.empty() == false)
		{
			D3D12_ROOT_PARAMETER1 parameter = {};
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
			parameter.DescriptorTable.NumDescriptorRanges = static_cast<UINT>(samplerRanges.size());
			parameter.DescriptorTable.pDescriptorRanges = samplerRanges.data();
			parameter.ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
			rootParameters.push_back(parameter);
		}
		for (const RhiPushConstantRange& range : layout.getPushConstantRanges())
		{
			if (range._valueCount == 0)
			{
				KEYH_ASSERT(false, "Push constant ranges require a shader stage and at least one 32-bit value.");
				return false;
			}

			D3D12_ROOT_PARAMETER1 parameter = {};
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			parameter.Constants.ShaderRegister = range._shaderRegister;
			parameter.Constants.RegisterSpace = range._registerSpace;
			parameter.Constants.Num32BitValues = range._valueCount;
			parameter.ShaderVisibility = D3D12ShaderStageInfo::getInfo(range._shaderStage)._visibility;
			rootParameters.push_back(parameter);
		}

		D3D12_VERSIONED_ROOT_SIGNATURE_DESC rootSignatureDesc = {};
		rootSignatureDesc.Version = D3D_ROOT_SIGNATURE_VERSION_1_1;
		rootSignatureDesc.Desc_1_1.NumParameters = static_cast<UINT>(rootParameters.size());
		rootSignatureDesc.Desc_1_1.pParameters = rootParameters.empty() == false ? rootParameters.data() : nullptr;
		rootSignatureDesc.Desc_1_1.NumStaticSamplers = 0;
		rootSignatureDesc.Desc_1_1.pStaticSamplers = nullptr;
		rootSignatureDesc.Desc_1_1.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT
			| D3D12_ROOT_SIGNATURE_FLAG_CBV_SRV_UAV_HEAP_DIRECTLY_INDEXED
			| D3D12_ROOT_SIGNATURE_FLAG_SAMPLER_HEAP_DIRECTLY_INDEXED;

		Microsoft::WRL::ComPtr<ID3DBlob> serializedRootSignature;
		Microsoft::WRL::ComPtr<ID3DBlob> errorBlob;
		HRESULT result = D3D12SerializeVersionedRootSignature(&rootSignatureDesc, &serializedRootSignature, &errorBlob);
		if (FAILED(result) || serializedRootSignature == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to serialize D3D12 root signature. HRESULT: 0x%X", result);
			return false;
		}

		result = _device->CreateRootSignature(0, serializedRootSignature->GetBufferPointer(),
			serializedRootSignature->GetBufferSize(), IID_PPV_ARGS(rootSignature.GetAddressOf()));
		if (FAILED(result) || rootSignature == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 root signature. HRESULT: 0x%X", result);
			return false;
		}
		return true;
	}

	IDXGIFactory7* D3D12Device::getDxgiFactory() const
	{
		if (!_factory)
		{
			if (_adapter == nullptr)
			{
				KEYH_ASSERT(false, "A valid DXGI adapter is required to retrieve its factory.");
				return nullptr;
			}
			const HRESULT result = _adapter->GetParent(IID_PPV_ARGS(&_factory));
			if (FAILED(result))
			{
				KEYH_ASSERT_ARGS(false, "Failed to retrieve DXGI factory from adapter. HRESULT: 0x%X", result);
				return nullptr;
			}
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

		_cbvSrvUavHeap = makePtr<D3D12GlobalResourceHeap>(_device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
		_samplerHeap = makePtr<D3D12GlobalResourceHeap>(_device.Get(), D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 256);
		if (_cbvSrvUavHeap == nullptr || _samplerHeap == nullptr
			|| _cbvSrvUavHeap->isValid() == false || _samplerHeap->isValid() == false)
			return false;
		
		RhiPipelineResourceLayout commonPipelineResourceLayout;
		RhiPushConstantRange materialIndexPushConstantRange;
		materialIndexPushConstantRange._shaderStage = EShaderStage::All;
		materialIndexPushConstantRange._shaderRegister = 0;
		materialIndexPushConstantRange._registerSpace = 0;
		materialIndexPushConstantRange._valueCount = 1;

		commonPipelineResourceLayout.addPushConstantRange(materialIndexPushConstantRange);
		
		if (createRootSignature(commonPipelineResourceLayout, _commonRootSignature) == false)
		{
			KEYH_ASSERT(false, "Failed to create common root signature for D3D12 device.");
			return false;
		}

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
		if (_device == nullptr || static_cast<uint8>(commandQueueType) >= static_cast<uint8>(ECommandQueueType::Count))
		{
			KEYH_ASSERT(false, "An initialized D3D12 device and valid command queue type are required.");
			return nullptr;
		}
		Ptr<IRhiCommandQueue> commandQueue = makePtr<IRhiCommandQueue, D3D12CommandQueue>(_device.Get(), commandQueueType);
		D3D12CommandQueue* d3d12CommandQueue = static_cast<D3D12CommandQueue*>(commandQueue.get());
		if (d3d12CommandQueue == nullptr || d3d12CommandQueue->isValid() == false)
			return nullptr;
		return commandQueue;
	}

	Ptr<IRhiCommandPool> D3D12Device::createCommandPool(ECommandQueueType commandQueueType, uint32 commandListCount)
	{
		if (_device == nullptr || commandListCount == 0
			|| static_cast<uint8>(commandQueueType) >= static_cast<uint8>(ECommandQueueType::Count))
		{
			KEYH_ASSERT(false, "D3D12 device must be initialized, command queue type valid, and command list count nonzero before creating a command pool.");
			return nullptr;
		}

		Ptr<IRhiCommandPool> commandPool = makePtr<IRhiCommandPool, D3D12CommandPool>(
			_device.Get()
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
		if (_device == nullptr || static_cast<uint8>(heapType) >= static_cast<uint8>(EHeapType::Count))
		{
			KEYH_ASSERT(false, "Buffer creation requires an initialized D3D12 device and valid heap type.");
			return nullptr;
		}

		Ptr<IRhiBuffer> buffer = makePtr<IRhiBuffer, D3D12Buffer>(_device.Get(), desc, heapType);
		D3D12Buffer* d3d12Buffer = static_cast<D3D12Buffer*>(buffer.get());
		if (d3d12Buffer == nullptr || d3d12Buffer->isValid() == false)
			return nullptr;
		return buffer;
	}

	Ptr<IRhiBufferView> D3D12Device::createUniformBufferView(IRhiBuffer* buffer)
	{
		if (_device == nullptr || _cbvSrvUavHeap == nullptr || buffer == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device, descriptor heap, and buffer are required to create a uniform buffer view.");
			return nullptr;
		}

		D3D12Buffer* d3d12Buffer = static_cast<D3D12Buffer*>(buffer);
		ID3D12Resource* resource = d3d12Buffer->getNativeResource();
		if (resource == nullptr || resource->GetDesc().Dimension != D3D12_RESOURCE_DIMENSION_BUFFER)
		{
			KEYH_ASSERT(false, "A valid buffer resource is required to create a uniform buffer view.");
			return nullptr;
		}
		if (d3d12Buffer->getHeapType() == EHeapType::Readback)
		{
			KEYH_ASSERT(false, "Readback heap buffers cannot be used as uniform buffer views.");
			return nullptr;
		}

		const uint64 resourceWidth = resource->GetDesc().Width;
		const uint64 alignedSize = (resourceWidth + D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT - 1)
			& ~(static_cast<uint64>(D3D12_CONSTANT_BUFFER_DATA_PLACEMENT_ALIGNMENT) - 1);
		if (alignedSize == 0 || alignedSize > UINT32_MAX)
		{
			KEYH_ASSERT(false, "Uniform buffer size must fit in a D3D12 constant buffer view.");
			return nullptr;
		}

		D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = {};
		D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = {};
		uint32 descriptorIndex = kInvalidUint32;
		if (_cbvSrvUavHeap->allocate(cpuHandle, gpuHandle, descriptorIndex) == false)
			return nullptr;

		D3D12_CONSTANT_BUFFER_VIEW_DESC viewDesc = {};
		viewDesc.BufferLocation = resource->GetGPUVirtualAddress();
		viewDesc.SizeInBytes = static_cast<UINT>(alignedSize);
		_device->CreateConstantBufferView(&viewDesc, cpuHandle);

		Microsoft::WRL::ComPtr<ID3D12Resource> retainedResource = resource;
		Ptr<IRhiBufferView> bufferView = makePtr<IRhiBufferView, D3D12BufferView>(
			_cbvSrvUavHeap.get(), keyh::move(retainedResource), descriptorIndex);
		if (bufferView == nullptr)
			_cbvSrvUavHeap->free(descriptorIndex);
		return bufferView;
	}
	
	Ptr<IRhiTexture> D3D12Device::createTexture(const RhiTextureDesc& desc)
	{
		if (_device == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device is required to create a texture.");
			return nullptr;
		}
		Ptr<IRhiTexture> texture = makePtr<IRhiTexture, D3D12Texture>(_device.Get(), desc);
		D3D12Texture* d3d12Texture = static_cast<D3D12Texture*>(texture.get());
		if (d3d12Texture == nullptr || d3d12Texture->isValid() == false)
			return nullptr;
		return texture;
	}
	
	Ptr<IRhiSampler> D3D12Device::createSampler(const RhiStaticSamplerDesc& desc)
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
		, const RhiRasterizerState& rasterizerState
		, const RhiBlendState& blendState
		, const RhiDepthStencilState& depthStencilState
		, const RhiInputLayoutState& inputLayoutState
		, const RhiRenderTargetState& renderTargetState
	)
	{
		ERhiPipelineType pipelineType = pipelineTemplate.getType();
		if (pipelineType != ERhiPipelineType::Graphics)
		{
			KEYH_ASSERT(false, "Unsupported pipeline type.");
			return nullptr;
		}

		D3D12GraphicsPipelineStateDesc pipelineStateDesc = {};

		D3D12RhiConverter::toD3D12GraphicsPipelineStateDesc(
			&shaderCache
			, _commonRootSignature.Get()
			, pipelineTemplate.getPrimitiveTopologyType()
			, rasterizerState
			, blendState
			, depthStencilState
			, inputLayoutState
			, renderTargetState
			, pipelineStateDesc
		);

		Microsoft::WRL::ComPtr<ID3D12PipelineState> nativePipelineState;
		HRESULT result = _device->CreateGraphicsPipelineState(
			&pipelineStateDesc._desc,
			IID_PPV_ARGS(&nativePipelineState)
		);

		return makePtr<IRhiPipelineObject, D3D12PipelineObject>(
			pipelineType
			, shaderCache
			, keyh::move(nativePipelineState)
		);
	}
	Ptr<IRhiPipelineObject> D3D12Device::createComputePipeline(
		const PipelineTemplate& pipelineTemplate
		, const ShaderCache& shaderCache
	)
	{
		ERhiPipelineType pipelineType = pipelineTemplate.getType();
		if (pipelineType != ERhiPipelineType::Compute)
		{
			KEYH_ASSERT(false, "Unsupported pipeline type.");
			return nullptr;
		}

		D3D12_COMPUTE_PIPELINE_STATE_DESC desc = D3D12RhiConverter::toD3D12ComputePipelineStateDesc(
			&shaderCache,
			nullptr
		);

		Microsoft::WRL::ComPtr<ID3D12PipelineState> nativePipelineState;
		_device->CreateComputePipelineState(
			&desc,
			IID_PPV_ARGS(&nativePipelineState)
		);

		return makePtr<IRhiPipelineObject, D3D12PipelineObject>(
			pipelineType
			, shaderCache
			, keyh::move(nativePipelineState)
		);
	}}



