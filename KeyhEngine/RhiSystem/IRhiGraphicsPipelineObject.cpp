#include "RhiSystemPch.h"
#include "D3D12Device.h"
#include "D3D12GraphicsPipeline.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	KEYH_REFLECT_DEFINE_BODY(RhiRasterizerDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiRenderTargetBlendDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiBlendDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiDepthStencilOpDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiDepthStencilDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiInputBindingDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiInputAttributeDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiInputLayoutDesc)
	KEYH_REFLECT_DEFINE_BODY(RhiGraphicsPipelineDesc)
	KEYH_REFLECT_DEFINE_DERIVED_BODY(IRhiGraphicsPipelineObject, IRhiPipelineObject)

	IRhiGraphicsPipelineObject::IRhiGraphicsPipelineObject(const RhiGraphicsPipelineDesc& desc)
		: _desc(desc)
	{}

	D3D12GraphicsPipeline::D3D12GraphicsPipeline(D3D12Device* device, const RhiGraphicsPipelineDesc& desc)
		: IRhiGraphicsPipelineObject(desc)
	{
		KEYH_ASSERT(desc._renderTargetFormats.size() <= D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT, "Render target count exceeds D3D12 maximum.");

		D3D12_INPUT_ELEMENT_DESC inputElements[D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT] = {};
		D3D12_GRAPHICS_PIPELINE_STATE_DESC pipelineStateDesc = toD3D12GraphicsPipelineStateDesc(
			desc,
			inputElements,
			static_cast<uint32>(_countof(inputElements)));

		const HRESULT hr = device->getNativeDevice()->CreateGraphicsPipelineState(&pipelineStateDesc, IID_PPV_ARGS(&_pipelineState));
		KEYH_ASSERT_ARGS(SUCCEEDED(hr), "Failed to create D3D12 graphics pipeline state. HRESULT: 0x%X", hr);
	}
}

#include "generated/IRhiGraphicsPipelineObject.reflect_generated.cpp.inl"
