#include "RhiSystemPch.h"
#include "D3D12PipelineObject.h"
#include "D3D12Device.h"
#include "D3D12RhiConvert.h"

namespace keyh
{
	D3D12PipelineObject::D3D12PipelineObject(D3D12Device* device, const RhiPipelineObjectDesc& desc)
		: _type(desc._type)
	{
		KEYH_ASSERT((desc._rootSignatureData == nullptr) == (desc._rootSignatureSizeInBytes == 0), "Root signature data and size must either both be set or both be empty.");
		KEYH_ASSERT(desc._type == ERhiPipelineType::Graphics || desc._type == ERhiPipelineType::Compute, "Pipeline type must be Graphics or Compute.");
		if (desc._rootSignatureData != nullptr && desc._rootSignatureSizeInBytes > 0)
		{
			const HRESULT rootSignatureResult = device->getNativeDevice()->CreateRootSignature(
				0,
				desc._rootSignatureData,
				desc._rootSignatureSizeInBytes,
				IID_PPV_ARGS(_rootSignature.GetAddressOf()));
			KEYH_ASSERT_ARGS(SUCCEEDED(rootSignatureResult), "Failed to create D3D12 root signature. HRESULT: 0x%X", rootSignatureResult);
		}

		HRESULT pipelineResult = E_INVALIDARG;
		switch (desc._type)
		{
		case ERhiPipelineType::Graphics:
		{
			KEYH_ASSERT(desc._renderTargetFormats.size() <= D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT, "Render target count exceeds D3D12 maximum.");
			D3D12_INPUT_ELEMENT_DESC inputElements[D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT] = {};
			D3D12_GRAPHICS_PIPELINE_STATE_DESC stateDesc = toD3D12GraphicsPipelineStateDesc(desc, inputElements, static_cast<uint32>(_countof(inputElements)));
			stateDesc.pRootSignature = _rootSignature.Get();
			pipelineResult = device->getNativeDevice()->CreateGraphicsPipelineState(&stateDesc, IID_PPV_ARGS(_pipelineState.GetAddressOf()));
			break;
		}
		case ERhiPipelineType::Compute:
		{
			D3D12_COMPUTE_PIPELINE_STATE_DESC stateDesc = {};
			stateDesc.pRootSignature = _rootSignature.Get();
			stateDesc.CS = toD3D12ShaderBytecode(desc._computeShader);
			stateDesc.NodeMask = 0;
			stateDesc.CachedPSO = {};
			stateDesc.Flags = D3D12_PIPELINE_STATE_FLAG_NONE;
			pipelineResult = device->getNativeDevice()->CreateComputePipelineState(&stateDesc, IID_PPV_ARGS(_pipelineState.GetAddressOf()));
			break;
		}
		default:
			KEYH_ASSERT(false, "Pipeline type must be Graphics or Compute.");
			break;
		}
		KEYH_ASSERT_ARGS(SUCCEEDED(pipelineResult), "Failed to create D3D12 pipeline state. HRESULT: 0x%X", pipelineResult);
	}
}
