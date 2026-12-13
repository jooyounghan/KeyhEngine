#pragma once
#include "RhiEnum.h"

namespace keyh
{
	class IRhiBuffer;
	class ShaderCache;
	struct RhiResourceTransition;
	struct RhiRasterizerState;
	struct RhiRenderTargetBlendState;
	struct RhiBlendState;
	struct RhiDepthStencilOpState;
	struct RhiDepthStencilState;
	struct RhiInputBinding;
	struct RhiInputLayoutState;
	struct RhiRenderTargetState;
	struct RhiTextureFootprint;

	struct D3D12GraphicsPipelineStateDesc
	{
		static constexpr uint32 kMaxInputElementCount = D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT;

		D3D12_GRAPHICS_PIPELINE_STATE_DESC	_desc;
		D3D12_INPUT_ELEMENT_DESC			_inputElements[D3D12_IA_VERTEX_INPUT_RESOURCE_SLOT_COUNT];
	};

	struct D3D12RhiConverter
	{
		static D3D12_ROOT_PARAMETER_TYPE toD3D12RootDescriptorType(EDescriptorType descriptorType);
		static EDescriptorType				toRhiDescriptorType(const D3D12_SHADER_INPUT_BIND_DESC& bindingDesc);

		static D3D12_HEAP_FLAGS	toD3D12HeapFlags(const RhiHeapDesc& desc);
		static D3D12_HEAP_DESC		toD3D12HeapDesc(const RhiHeapDesc& desc);

		static D3D12_SHADER_BYTECODE toD3D12ShaderBytecode(const DynamicDataBuffer<byte>& shaderBlob);

		static D3D12_RESOURCE_DESC toD3D12ResourceDesc(const RhiBufferDesc& desc);
		static D3D12_RESOURCE_STATES toD3D12ResourceStates(EResourceStateFlag resourceStateFlags);
		static D3D12_RESOURCE_STATES toD3D12InitialBufferState(const RhiBufferDesc& desc, EHeapType heapType);
		static D3D12_RESOURCE_DESC toD3D12ResourceDesc(const RhiTextureDesc& desc);
		static D3D12_SHADER_RESOURCE_VIEW_DESC toD3D12TextureSrvDesc(const RhiTextureDesc& desc, bool isCubeMap);
		static RhiTextureFootprint toRhiTextureFootprint(
			const D3D12_PLACED_SUBRESOURCE_FOOTPRINT& footprint, uint32 rowCount, uint64 rowSize);
		static D3D12_PLACED_SUBRESOURCE_FOOTPRINT toD3D12TextureFootprint(
			EResourceFormat format, const RhiTextureFootprint& footprint);

		static D3D12_SAMPLER_DESC toD3D12SamplerDesc(const RhiSamplerDesc& desc);

		static D3D12_RASTERIZER_DESC toD3D12RasterizerDesc(const RhiRasterizerState& rasterizerState);

		static D3D12_RENDER_TARGET_BLEND_DESC toD3D12RenderTargetBlendDesc(const RhiRenderTargetBlendState& renderTargetBlendState);
		static D3D12_BLEND_DESC toD3D12BlendDesc(const RhiBlendState& blendState);

		static D3D12_DEPTH_STENCILOP_DESC toD3D12DepthStencilOpDesc(const RhiDepthStencilOpState& depthStencilOpState);
		static D3D12_DEPTH_STENCIL_DESC toD3D12DepthStencilDesc(const RhiDepthStencilState& depthStencilState);

		static D3D12_INPUT_CLASSIFICATION toD3D12InputClassification(EVertexInputRate inputRate);
		static D3D12_INPUT_LAYOUT_DESC toD3D12InputLayoutDesc(
			const RhiInputLayoutState& desc,
			D3D12_INPUT_ELEMENT_DESC* outInputElements,
			uint32 maxInputElementCount
		);

		static D3D12_VERTEX_BUFFER_VIEW toD3D12VertexBufferView(const RhiVertexBufferView& view);

		static D3D12_RESOURCE_BARRIER toD3D12ResourceTransition(const RhiResourceTransition& transition);
		static D3D12_RESOURCE_BARRIER toD3D12UnorderedAccessBarrier(IRhiBuffer* buffer);

		static DXGI_SWAP_CHAIN_DESC1 toDXGISwapChainDesc1(const RHISwapChainDesc& desc);

		static RhiTextureDesc toRhiTextureDesc(const RHISwapChainDesc& desc);

		static void toD3D12GraphicsPipelineStateDesc(
			const ShaderCache* shaderCache
			, ID3D12RootSignature* rootSignature
			, EPrimitiveTopologyType primitiveTopologyType
			, const RhiRasterizerState& rasterizerState
			, const RhiBlendState& blendState
			, const RhiDepthStencilState& depthStencilState
			, const RhiInputLayoutState& inputLayoutState
			, const RhiRenderTargetState& renderTargetState
			, D3D12GraphicsPipelineStateDesc& outDesc
		);

		static D3D12_COMPUTE_PIPELINE_STATE_DESC toD3D12ComputePipelineStateDesc(
			const ShaderCache* shaderCache
			, ID3D12RootSignature* rootSignature
		);
	};
}

