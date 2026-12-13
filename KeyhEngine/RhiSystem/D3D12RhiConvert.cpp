#include "RhiSystemPch.h"
#include "D3D12RhiConvert.h"
#include "IRhiTexture.h"

#include "RhiResourceTransition.h"
#include "RhiRasterizerStateManager.h"
#include "RhiBlendStateManager.h"
#include "RhiDepthStencilStateManager.h"
#include "RhiInputLayoutStateManager.h"
#include "RhiRenderTargetStateManager.h"
#include "RhiPipelineManager.h"

#include "ShaderCache.h"

namespace keyh
{
	D3D12_SHADER_RESOURCE_VIEW_DESC D3D12RhiConverter::toD3D12TextureSrvDesc(const RhiTextureDesc& desc, bool isCubeMap)
	{
		static constexpr uint32 kCubeFaceCount = 6;
		D3D12_SHADER_RESOURCE_VIEW_DESC result = {};
		result.Format = D3D12ResourceFormatInfo::getInfo(desc._format)._format;
		result.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		const uint32 mipLevels = desc._mipLevels == 0 ? UINT32_MAX : desc._mipLevels;
		if (isCubeMap)
		{
			if (desc._depthOrArraySize == kCubeFaceCount)
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBE;
				result.TextureCube.MipLevels = mipLevels;
			}
			else
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURECUBEARRAY;
				result.TextureCubeArray.MipLevels = mipLevels;
				result.TextureCubeArray.NumCubes = desc._depthOrArraySize / kCubeFaceCount;
			}
		}
		else if (desc._dimension == EResourceDimension::Texture1D)
		{
			if (desc._depthOrArraySize == 1)
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1D;
				result.Texture1D.MipLevels = mipLevels;
			}
			else
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE1DARRAY;
				result.Texture1DArray.MipLevels = mipLevels;
				result.Texture1DArray.ArraySize = desc._depthOrArraySize;
			}
		}
		else if (desc._dimension == EResourceDimension::Texture2D)
		{
			if (desc._sampleCount > 1)
			{
				result.ViewDimension = desc._depthOrArraySize == 1 ? D3D12_SRV_DIMENSION_TEXTURE2DMS : D3D12_SRV_DIMENSION_TEXTURE2DMSARRAY;
				if (desc._depthOrArraySize > 1)
					result.Texture2DMSArray.ArraySize = desc._depthOrArraySize;
			}
			else if (desc._depthOrArraySize == 1)
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
				result.Texture2D.MipLevels = mipLevels;
			}
			else
			{
				result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2DARRAY;
				result.Texture2DArray.MipLevels = mipLevels;
				result.Texture2DArray.ArraySize = desc._depthOrArraySize;
			}
		}
		else if (desc._dimension == EResourceDimension::Texture3D)
		{
			result.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE3D;
			result.Texture3D.MipLevels = mipLevels;
		}
		return result;
	}

	RhiTextureFootprint D3D12RhiConverter::toRhiTextureFootprint(
		const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint, uint32 rowCount, uint64 rowSize)
	{
		RhiTextureFootprint result;
		result._offset = footprint.Offset;
		result._rowSize = rowSize;
		result._rowPitch = footprint.Footprint.RowPitch;
		result._rowCount = rowCount;
		result._width = footprint.Footprint.Width;
		result._height = footprint.Footprint.Height;
		result._depth = footprint.Footprint.Depth;
		return result;
	}

	D3D12_PLACED_SUBRESOURCE_FOOTPRINT D3D12RhiConverter::toD3D12TextureFootprint(
		EResourceFormat format, const RhiTextureFootprint& footprint)
	{
		D3D12_PLACED_SUBRESOURCE_FOOTPRINT result = {};
		result.Offset = footprint._offset;
		result.Footprint.Format = D3D12ResourceFormatInfo::getInfo(format)._format;
		result.Footprint.Width = footprint._width;
		result.Footprint.Height = footprint._height;
		result.Footprint.Depth = footprint._depth;
		result.Footprint.RowPitch = footprint._rowPitch;
		return result;
	}

	D3D12_ROOT_PARAMETER_TYPE D3D12RhiConverter::toD3D12RootDescriptorType(EDescriptorType descriptorType)
	{
		switch (descriptorType)
		{
		case EDescriptorType::UniformBuffer:
			return D3D12_ROOT_PARAMETER_TYPE_CBV;
		case EDescriptorType::StorageBufferReadOnly:
			return D3D12_ROOT_PARAMETER_TYPE_SRV;
		case EDescriptorType::StorageBufferReadWrite:
			return D3D12_ROOT_PARAMETER_TYPE_UAV;
		default:
			KEYH_ASSERT(false, "Only buffer descriptor types can be converted to D3D12 root descriptors.");
			return D3D12_ROOT_PARAMETER_TYPE_CBV;
		}
	}

	EDescriptorType D3D12RhiConverter::toRhiDescriptorType(const D3D12_SHADER_INPUT_BIND_DESC& bindingDesc)
	{
		switch (bindingDesc.Type)
		{
		case D3D_SIT_CBUFFER:
		case D3D_SIT_TBUFFER:
			return EDescriptorType::UniformBuffer;
		case D3D_SIT_TEXTURE:
			return bindingDesc.Dimension == D3D_SRV_DIMENSION_BUFFER ? EDescriptorType::StorageBufferReadOnly : EDescriptorType::SampledImage;
		case D3D_SIT_SAMPLER:
			return EDescriptorType::Sampler;
		case D3D_SIT_UAV_RWTYPED:
			return bindingDesc.Dimension == D3D_SRV_DIMENSION_BUFFER ? EDescriptorType::StorageBufferReadWrite : EDescriptorType::StorageImage;
		case D3D_SIT_STRUCTURED:
		case D3D_SIT_BYTEADDRESS:
			return EDescriptorType::StorageBufferReadOnly;
		case D3D_SIT_UAV_RWSTRUCTURED:
		case D3D_SIT_UAV_RWBYTEADDRESS:
		case D3D_SIT_UAV_APPEND_STRUCTURED:
		case D3D_SIT_UAV_CONSUME_STRUCTURED:
		case D3D_SIT_UAV_RWSTRUCTURED_WITH_COUNTER:
			return EDescriptorType::StorageBufferReadWrite;
		default:
			return EDescriptorType::Unknown;
		}
	}
	D3D12_HEAP_FLAGS D3D12RhiConverter::toD3D12HeapFlags(const RhiHeapDesc& desc)
	{
		D3D12_HEAP_FLAGS flags = D3D12_HEAP_FLAG_NONE;
		InfoList infoList = D3D12HeapFlagInfo::getInfoList(desc._heapFlags);
		for (uint32 idx = 0; idx < infoList._count; ++idx)
		{
			const D3D12HeapFlagInfo* heapFlagInfo = infoList._items[idx];
			if (heapFlagInfo != nullptr)
				flags |= heapFlagInfo->_flag;
		}
		return flags;
	}

	D3D12_HEAP_DESC D3D12RhiConverter::toD3D12HeapDesc(const RhiHeapDesc& desc)
	{
		D3D12_HEAP_DESC d3dDesc = {};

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

	D3D12_SHADER_BYTECODE D3D12RhiConverter::toD3D12ShaderBytecode(const DynamicDataBuffer<byte>& shaderBlob)
	{
		D3D12_SHADER_BYTECODE shaderBytecode = {};
		shaderBytecode.pShaderBytecode = shaderBlob.getBuffer();
		shaderBytecode.BytecodeLength = shaderBlob.size();
		return shaderBytecode;
	}
	
	D3D12_RESOURCE_DESC D3D12RhiConverter::toD3D12ResourceDesc(const RhiBufferDesc& desc)
	{
		D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE;
		InfoList infoList = D3D12ResourceFlagInfo::getInfoList(desc._resourceFlags);
		for (uint32 idx = 0; idx < infoList._count; ++idx)
		{
			const D3D12ResourceFlagInfo* resourceFlagInfo = infoList._items[idx];
			if (resourceFlagInfo != nullptr)
			{
				flags |= resourceFlagInfo->_flag;
			}
		}

		D3D12_RESOURCE_DESC resourceDesc = {};
		resourceDesc.Dimension = D3D12ResourceDimensionInfo::getInfo(desc._dimension)._dimension;
		resourceDesc.Width = desc._width;
		resourceDesc.Height = desc._height;
		resourceDesc.DepthOrArraySize = desc._depth;
		resourceDesc.MipLevels = 1;
		resourceDesc.Format = D3D12ResourceFormatInfo::getInfo(desc._format)._format;
		resourceDesc.SampleDesc.Count = 1;
		resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
		resourceDesc.Flags = flags;

		return resourceDesc;
	}

	D3D12_RESOURCE_STATES D3D12RhiConverter::toD3D12ResourceStates(EResourceStateFlag resourceStateFlags)
	{
		D3D12_RESOURCE_STATES states = D3D12_RESOURCE_STATE_COMMON;
		InfoList infoList = D3D12ResourceStateInfo::getInfoList(resourceStateFlags);
		for (uint32 idx = 0; idx < infoList._count; ++idx)
		{
			const D3D12ResourceStateInfo* resourceStateInfo = infoList._items[idx];
			if (resourceStateInfo != nullptr)
			{
				states |= resourceStateInfo->_state;
			}
		}
		return states;
	}
	
	D3D12_RESOURCE_STATES D3D12RhiConverter::toD3D12InitialBufferState(const RhiBufferDesc& desc, EHeapType heapType)
	{
		if (heapType == EHeapType::Upload)
			return D3D12_RESOURCE_STATE_GENERIC_READ;
		if (heapType == EHeapType::Readback)
			return D3D12_RESOURCE_STATE_COPY_DEST;
		return toD3D12ResourceStates(desc._resourceStateFlags);
	}

	D3D12_RESOURCE_DESC D3D12RhiConverter::toD3D12ResourceDesc(const RhiTextureDesc& desc)
	{
		KEYH_ASSERT(desc._depthOrArraySize <= UINT16_MAX, "Texture depth or array size exceeds D3D12 limits.");
		KEYH_ASSERT(desc._mipLevels <= UINT16_MAX, "Texture mip level count exceeds D3D12 limits.");

		D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE;
		InfoList infoList = D3D12ResourceFlagInfo::getInfoList(desc._resourceFlags);
		for (uint32 idx = 0; idx < infoList._count; ++idx)
		{
			const D3D12ResourceFlagInfo* resourceFlagInfo = infoList._items[idx];
			if (resourceFlagInfo != nullptr)
			{
				flags |= resourceFlagInfo->_flag;
			}
		}

		D3D12_RESOURCE_DESC resourceDesc = {};
		resourceDesc.Dimension = D3D12ResourceDimensionInfo::getInfo(desc._dimension)._dimension;
		resourceDesc.Width = desc._width;
		resourceDesc.Height = desc._height;
		resourceDesc.DepthOrArraySize = static_cast<uint16>(desc._depthOrArraySize);
		resourceDesc.MipLevels = static_cast<uint16>(desc._mipLevels);
		resourceDesc.Format = D3D12ResourceFormatInfo::getInfo(desc._format)._format;
		resourceDesc.SampleDesc.Count = desc._sampleCount == 0 ? 1 : desc._sampleCount;
		resourceDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		resourceDesc.Flags = flags;
		return resourceDesc;
	}

	D3D12_SAMPLER_DESC D3D12RhiConverter::toD3D12SamplerDesc(const RhiSamplerDesc& desc)
	{
		D3D12_SAMPLER_DESC samplerDesc = {};

		samplerDesc.Filter = D3D12FilterInfo::getInfo(desc._filter)._filter;
		samplerDesc.AddressU = D3D12SamplerAddressModeInfo::getInfo(desc._addressU)._addressMode;
		samplerDesc.AddressV = D3D12SamplerAddressModeInfo::getInfo(desc._addressV)._addressMode;
		samplerDesc.AddressW = D3D12SamplerAddressModeInfo::getInfo(desc._addressW)._addressMode;
		samplerDesc.MipLODBias = 0.0f;
		samplerDesc.MaxAnisotropy = 1;
		samplerDesc.ComparisonFunc = D3D12ComparisonFunctionInfo::getInfo(desc._comparisonFunc)._comparisonFunc;
		samplerDesc.BorderColor[0] = 0.0f;
		samplerDesc.BorderColor[1] = 0.0f;
		samplerDesc.BorderColor[2] = 0.0f;
		samplerDesc.BorderColor[3] = 0.0f;
		samplerDesc.MinLOD = 0.0f;
		samplerDesc.MaxLOD = D3D12_FLOAT32_MAX;
		return samplerDesc;
	}
	
	D3D12_RASTERIZER_DESC D3D12RhiConverter::toD3D12RasterizerDesc(const RhiRasterizerState& rasterizerState)
	{
		D3D12_RASTERIZER_DESC rasterizerDesc = {};
		rasterizerDesc.FillMode = D3D12FillModeInfo::getInfo(rasterizerState._fillMode)._fillMode;
		rasterizerDesc.CullMode = D3D12CullModeInfo::getInfo(rasterizerState._cullMode)._cullMode;
		rasterizerDesc.FrontCounterClockwise = rasterizerState._frontCounterClockwise ? TRUE : FALSE;
		rasterizerDesc.DepthBias = rasterizerState._depthBias;
		rasterizerDesc.DepthBiasClamp = 0.f;
		rasterizerDesc.SlopeScaledDepthBias = rasterizerState._slopeScaledDepthBias;
		rasterizerDesc.DepthClipEnable = TRUE;
		rasterizerDesc.MultisampleEnable = FALSE;
		rasterizerDesc.AntialiasedLineEnable = FALSE;
		rasterizerDesc.ForcedSampleCount = 0;
		rasterizerDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
		return rasterizerDesc;
	}

	D3D12_RENDER_TARGET_BLEND_DESC D3D12RhiConverter::toD3D12RenderTargetBlendDesc(const RhiRenderTargetBlendState& renderTargetBlendState)
	{
		D3D12_RENDER_TARGET_BLEND_DESC rtBlendDesc = {};
		rtBlendDesc.BlendEnable = renderTargetBlendState._blendEnable ? TRUE : FALSE;
		rtBlendDesc.LogicOpEnable = renderTargetBlendState._logicOpEnable ? TRUE : FALSE;
		rtBlendDesc.SrcBlend = D3D12BlendFactorInfo::getInfo(renderTargetBlendState._srcBlend)._blend;
		rtBlendDesc.DestBlend = D3D12BlendFactorInfo::getInfo(renderTargetBlendState._destBlend)._blend;
		rtBlendDesc.BlendOp = D3D12BlendOpInfo::getInfo(renderTargetBlendState._blendOp)._blendOp;
		rtBlendDesc.SrcBlendAlpha = D3D12BlendFactorInfo::getInfo(renderTargetBlendState._srcBlendAlpha)._blend;
		rtBlendDesc.DestBlendAlpha = D3D12BlendFactorInfo::getInfo(renderTargetBlendState._destBlendAlpha)._blend;
		rtBlendDesc.BlendOpAlpha = D3D12BlendOpInfo::getInfo(renderTargetBlendState._blendOpAlpha)._blendOp;
		rtBlendDesc.LogicOp = D3D12LogicOpInfo::getInfo(renderTargetBlendState._logicOp)._logicOp;
		rtBlendDesc.RenderTargetWriteMask = static_cast<UINT8>(renderTargetBlendState._renderTargetWriteMask);
		return rtBlendDesc;
	}

	D3D12_BLEND_DESC D3D12RhiConverter::toD3D12BlendDesc(const RhiBlendState& blendState)
	{
		D3D12_BLEND_DESC blendDesc = {};
		KEYH_ASSERT(blendState._renderTarget.size() <= RhiBlendState::kMaxRenderTargets, "Render target blend count exceeds the common RHI maximum.");
		blendDesc.AlphaToCoverageEnable = blendState._alphaToCoverageEnable ? TRUE : FALSE;
		blendDesc.IndependentBlendEnable = blendState._independentBlendEnable ? TRUE : FALSE;
		for (uint32 idx = 0; idx < RhiBlendState::kMaxRenderTargets; ++idx)
		{
			blendDesc.RenderTarget[idx] = idx < blendState._renderTarget.size()
				? toD3D12RenderTargetBlendDesc(blendState._renderTarget[idx])
				: toD3D12RenderTargetBlendDesc(RhiRenderTargetBlendState());
		}
		return blendDesc;
	}

	D3D12_DEPTH_STENCILOP_DESC D3D12RhiConverter::toD3D12DepthStencilOpDesc(const RhiDepthStencilOpState& depthStencilOpState)
	{
		D3D12_DEPTH_STENCILOP_DESC opDesc = {};
		opDesc.StencilFailOp = D3D12StencilOpInfo::getInfo(depthStencilOpState._stencilFailOp)._stencilOp;
		opDesc.StencilDepthFailOp = D3D12StencilOpInfo::getInfo(depthStencilOpState._stencilDepthFailOp)._stencilOp;
		opDesc.StencilPassOp = D3D12StencilOpInfo::getInfo(depthStencilOpState._stencilPassOp)._stencilOp;
		opDesc.StencilFunc = D3D12ComparisonFunctionInfo::getInfo(depthStencilOpState._stencilFunc)._comparisonFunc;
		return opDesc;
	}
	
	D3D12_DEPTH_STENCIL_DESC D3D12RhiConverter::toD3D12DepthStencilDesc(const RhiDepthStencilState& depthStencilState)
	{
		D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
		depthStencilDesc.DepthEnable = depthStencilState._depthEnable ? TRUE : FALSE;
		depthStencilDesc.DepthWriteMask = depthStencilState._depthWriteEnable ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
		depthStencilDesc.DepthFunc = D3D12ComparisonFunctionInfo::getInfo(depthStencilState._depthFunc)._comparisonFunc;
		depthStencilDesc.StencilEnable = depthStencilState._stencilEnable ? TRUE : FALSE;
		depthStencilDesc.StencilReadMask = depthStencilState._stencilReadMask;
		depthStencilDesc.StencilWriteMask = depthStencilState._stencilWriteMask;
		depthStencilDesc.FrontFace = toD3D12DepthStencilOpDesc(depthStencilState._frontFace);
		depthStencilDesc.BackFace = toD3D12DepthStencilOpDesc(depthStencilState._backFace);
		return depthStencilDesc;
	}

	D3D12_INPUT_CLASSIFICATION D3D12RhiConverter::toD3D12InputClassification(EVertexInputRate inputRate)
	{
		switch (inputRate)
		{
		case EVertexInputRate::PerVertex:
			return D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
		case EVertexInputRate::PerInstance:
			return D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA;
		default:
			KEYH_ASSERT(false, "Unsupported vertex input rate.");
			return D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
		}
	}
	
	D3D12_INPUT_LAYOUT_DESC D3D12RhiConverter::toD3D12InputLayoutDesc(
		const RhiInputLayoutState& inputLayoutState
		, D3D12_INPUT_ELEMENT_DESC* outInputElements
		, uint32 maxInputElementCount
	)
	{
		KEYH_ASSERT(inputLayoutState._bindings.size() <= D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT, "Input binding count exceeds D3D12 maximum.");
		KEYH_ASSERT(inputLayoutState._attributes.size() <= maxInputElementCount, "Input attribute count exceeds the provided D3D12 input element capacity.");
		KEYH_ASSERT(inputLayoutState._attributes.empty() || outInputElements != nullptr, "D3D12 input element storage must be provided when input attributes are present.");

		for (uint32 idx = 0; idx < inputLayoutState._bindings.size(); ++idx)
		{
			const RhiInputBinding& inputBinding = inputLayoutState._bindings[idx];
			KEYH_ASSERT(inputBinding._strideInBytes > 0, "Input bindings must specify a non-zero stride.");
		}

		for (uint32 idx = 0; idx < inputLayoutState._attributes.size(); ++idx)
		{
			const RhiInputAttribute& inputAttribute = inputLayoutState._attributes[idx];
			const RhiInputBinding* inputBinding = inputLayoutState.findInputBinding(inputAttribute._binding);

			KEYH_ASSERT(inputBinding != nullptr, "Each input attribute must reference a valid input binding.");
			KEYH_ASSERT(inputAttribute._semanticName.empty() == false, "Each D3D12 input attribute must specify the matching HLSL semantic name.");
			KEYH_ASSERT(inputAttribute._format != EResourceFormat::Unknown, "Input attributes must use a concrete resource format.");
			KEYH_ASSERT(inputBinding->_inputRate != EVertexInputRate::PerInstance || inputBinding->_instanceStepRate > 0, "Per-instance input bindings must specify a non-zero step rate.");

			D3D12_INPUT_ELEMENT_DESC& inputElement = outInputElements[idx];
			inputElement.SemanticName = inputAttribute._semanticName.c_str();
			inputElement.SemanticIndex = inputAttribute._semanticIndex;
			inputElement.Format = D3D12ResourceFormatInfo::getInfo(inputAttribute._format)._format;
			inputElement.InputSlot = inputAttribute._binding;
			inputElement.AlignedByteOffset = inputAttribute._offsetInBytes;
			inputElement.InputSlotClass = toD3D12InputClassification(inputBinding->_inputRate);
			inputElement.InstanceDataStepRate = inputBinding->_inputRate == EVertexInputRate::PerInstance
				? inputBinding->_instanceStepRate
				: 0;
		}

		D3D12_INPUT_LAYOUT_DESC inputLayoutDesc = {};
		inputLayoutDesc.pInputElementDescs = inputLayoutState._attributes.empty() ? nullptr : outInputElements;
		inputLayoutDesc.NumElements = static_cast<UINT>(inputLayoutState._attributes.size());
		return inputLayoutDesc;
	}
	
	D3D12_VERTEX_BUFFER_VIEW D3D12RhiConverter::toD3D12VertexBufferView(const RhiVertexBufferView& view)
	{
		D3D12_VERTEX_BUFFER_VIEW d3dView = {};
		KEYH_ASSERT(view._buffer != nullptr, "Vertex buffer view must reference an RHI buffer.");
		const D3D12Buffer* buffer = static_cast<const D3D12Buffer*>(view._buffer);
		ID3D12Resource* resource = buffer->getNativeResource();
		KEYH_ASSERT(resource != nullptr, "Vertex buffer view must reference a valid D3D12 buffer resource.");
		d3dView.BufferLocation = resource != nullptr ? resource->GetGPUVirtualAddress() + view._offsetInBytes : 0;
		d3dView.SizeInBytes = view._sizeInBytes;
		d3dView.StrideInBytes = view._strideInBytes;
		return d3dView;
	}
	
	D3D12_RESOURCE_BARRIER D3D12RhiConverter::toD3D12ResourceTransition(const RhiResourceTransition& transition)
	{
		ID3D12Resource* pResource = nullptr;
		if (transition._target == EResourceTransitionTarget::Buffer && transition._buffer != nullptr)
		{
			pResource = static_cast<D3D12Buffer*>(transition._buffer)->getNativeResource();
		}
		else if (transition._target == EResourceTransitionTarget::Texture && transition._texture != nullptr)
		{
			pResource = static_cast<D3D12Texture*>(transition._texture)->getNativeResource();
		}

		KEYH_ASSERT(pResource != nullptr, "Resource barrier target must have a valid native resource.");

		D3D12_RESOURCE_BARRIER d3dBarrier = {};
		d3dBarrier.Type = D3D12ResourceBarrierTypeInfo::getInfo(EResourceBarrierType::Transition)._barrierType;
		d3dBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		d3dBarrier.Transition.pResource = pResource;
		d3dBarrier.Transition.StateBefore = toD3D12ResourceStates(transition._stateBefore);
		d3dBarrier.Transition.StateAfter = toD3D12ResourceStates(transition._stateAfter);
		d3dBarrier.Transition.Subresource = transition._subresource;
		return d3dBarrier;
	}

	D3D12_RESOURCE_BARRIER D3D12RhiConverter::toD3D12UnorderedAccessBarrier(IRhiBuffer* buffer)
	{
		D3D12_RESOURCE_BARRIER d3dBarrier = {};
		d3dBarrier.Type = D3D12ResourceBarrierTypeInfo::getInfo(EResourceBarrierType::UnorderedAccess)._barrierType;
		d3dBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
		d3dBarrier.UAV.pResource = static_cast<D3D12Buffer*>(buffer)->getNativeResource();
		return d3dBarrier;
	}
	
	DXGI_SWAP_CHAIN_DESC1 D3D12RhiConverter::toDXGISwapChainDesc1(const RHISwapChainDesc& desc)
	{
		DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
		swapChainDesc.Width = desc._width;
		swapChainDesc.Height = desc._height;
		swapChainDesc.Format = D3D12ResourceFormatInfo::getInfo(desc._format)._format;
		swapChainDesc.Stereo = FALSE;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = desc._bufferCount;
		swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
		swapChainDesc.Flags = 0;
		return swapChainDesc;
	}
	
	RhiTextureDesc D3D12RhiConverter::toRhiTextureDesc(const RHISwapChainDesc& desc)
	{
		RhiTextureDesc textureDesc;
		textureDesc._width = desc._width;
		textureDesc._height = desc._height;
		textureDesc._format = desc._format;
		textureDesc._dimension = EResourceDimension::Texture2D;
		textureDesc._resourceFlags = EResourceFlag::RenderTarget;
		textureDesc._resourceStateFlags = EResourceStateFlag::Common;
		return textureDesc;
	}

	void D3D12RhiConverter::toD3D12GraphicsPipelineStateDesc(
		const ShaderCache* shaderCache
		, ID3D12RootSignature* rootSignature
		, EPrimitiveTopologyType primitiveTopologyType
		, const RhiRasterizerState& rasterizerState
		, const RhiBlendState& blendState
		, const RhiDepthStencilState& depthStencilState
		, const RhiInputLayoutState& inputLayoutState
		, const RhiRenderTargetState& renderTargetState
		, D3D12GraphicsPipelineStateDesc& outDesc
	)
	{
		D3D12_GRAPHICS_PIPELINE_STATE_DESC& psoDesc = outDesc._desc;

		for (uint8 idx = 0; idx < static_cast<uint8>(EShaderStage::Count); ++idx)
		{
			const EShaderStage shaderStage = static_cast<EShaderStage>(idx);
			const ShaderBlob* shaderBlob = shaderCache->getShaderBlob(shaderStage);
			if (shaderBlob != nullptr && shaderBlob->getShaderBlob().size() > 0)
			{
				switch (shaderStage)
				{
				case EShaderStage::Vertex: psoDesc.VS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob()); break;
				case EShaderStage::Pixel: psoDesc.PS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob()); break;
				case EShaderStage::Hull: psoDesc.HS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob()); break;
				case EShaderStage::Domain: psoDesc.DS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob()); break;
				case EShaderStage::Geometry: psoDesc.GS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob()); break;
				default:
					KEYH_ASSERT_DEV_ARGS(false, "Unsupported shader stage for graphics pipeline state conversion: %u", static_cast<uint32>(shaderStage));
				}
			}
		}

		psoDesc.pRootSignature = rootSignature;

		psoDesc.BlendState = toD3D12BlendDesc(blendState);
		psoDesc.SampleMask = UINT32_MAX;
		psoDesc.RasterizerState = toD3D12RasterizerDesc(rasterizerState);
		psoDesc.DepthStencilState = toD3D12DepthStencilDesc(depthStencilState);
		psoDesc.InputLayout = toD3D12InputLayoutDesc(inputLayoutState, outDesc._inputElements, D3D12GraphicsPipelineStateDesc::kMaxInputElementCount);
		psoDesc.IBStripCutValue = D3D12_INDEX_BUFFER_STRIP_CUT_VALUE_DISABLED;
		psoDesc.PrimitiveTopologyType = D3D12PrimitiveTopologyTypeInfo::getInfo(primitiveTopologyType)._topologyType;

		const Vector<EResourceFormat>& renderTargetFormats = renderTargetState.getRenderTargetFormats();
		uint32 numRenderTargets = static_cast<uint32>(renderTargetFormats.size());
		psoDesc.NumRenderTargets = numRenderTargets;

		if (numRenderTargets > 0)
		{
			for (uint32 idx = 0; idx < numRenderTargets; ++idx)
			{
				psoDesc.RTVFormats[idx] = D3D12ResourceFormatInfo::getInfo(renderTargetFormats[idx])._format;
			}
		}

		psoDesc.DSVFormat = D3D12ResourceFormatInfo::getInfo(renderTargetState.getDepthStencilFormat())._format;
		psoDesc.SampleDesc.Count = renderTargetState.getSampleCount() == 0 ? 1 : renderTargetState.getSampleCount();
		psoDesc.SampleDesc.Quality = 0;
		psoDesc.NodeMask = 0;
		psoDesc.CachedPSO = {};
		psoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
	}
	
	D3D12_COMPUTE_PIPELINE_STATE_DESC D3D12RhiConverter::toD3D12ComputePipelineStateDesc(
		const ShaderCache* shaderCache
		, ID3D12RootSignature* rootSignature
	)
	{
		D3D12_COMPUTE_PIPELINE_STATE_DESC psoDesc = {};

		const ShaderBlob* shaderBlob = shaderCache->getShaderBlob(EShaderStage::Compute);
		if (shaderBlob == nullptr)
		{
			KEYH_ASSERT_DEV(false, "Compute pipeline state conversion requires a valid compute shader blob in the shader cache.");
			return psoDesc;
		}

		psoDesc.pRootSignature = rootSignature;
		psoDesc.CS = toD3D12ShaderBytecode(shaderBlob->getShaderBlob());
		psoDesc.NodeMask = 0;
		psoDesc.CachedPSO = {};
		psoDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
		return psoDesc;
	}
}
