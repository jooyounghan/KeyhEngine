#include "RhiSystemPch.h"
#include "D3D12PipelineObject.h"
#include "D3D12Device.h"
#include "D3D12RhiConvert.h"
#include "RhiPipelineResourceLayout.h"

#include "PipelineTemplate.h"
#include "ShaderCache.h"

namespace keyh
{
	D3D12PipelineObject::D3D12PipelineObject(
		D3D12Device* device,
		const PipelineTemplate* pipelineTemplate,
		const ShaderCache* shaderCache,
		const RhiPipelineResourceLayout* commonPipelineResourceLayout)
		: IRhiPipelineObject(pipelineTemplate, shaderCache)
		, _type(pipelineTemplate != nullptr ? pipelineTemplate->getType() : ERhiPipelineType::Graphics)
	{
		KEYH_ASSERT_DEV(pipelineTemplate != nullptr, "A pipeline template is required to create a D3D12 pipeline object.");
		KEYH_ASSERT_DEV(shaderCache != nullptr, "A shader cache is required to create a D3D12 pipeline object.");
		if (pipelineTemplate == nullptr || shaderCache == nullptr)
			return;

		if (device == nullptr || device->getNativeDevice() == nullptr)
		{
			KEYH_ASSERT(false, "An initialized D3D12 device is required to create a pipeline object.");
			return;
		}

		const DynamicDataBuffer<byte>* rootSignatureBlob = nullptr;
		const HashMap<EShaderStage, ShaderBlob>& shaderBlobMap = shaderCache->getShaderBlobs();
		for (const HashMap<EShaderStage, ShaderBlob>::Bucket& shaderBlobBucket : shaderBlobMap)
		{
			const ShaderBlob& shaderBlob = shaderBlobBucket.value();
			if (shaderBlob.getRootSignatureBlob().size() > 0)
			{
				rootSignatureBlob = &shaderBlob.getRootSignatureBlob();
				break;
			}
		}

		if (rootSignatureBlob != nullptr)
		{
			const HRESULT rootSignatureResult = device->getNativeDevice()->CreateRootSignature(
				0, rootSignatureBlob->getBuffer(), rootSignatureBlob->size(), __uuidof(ID3D12RootSignature),
				reinterpret_cast<void**>(_rootSignature.GetAddressOf()));
			KEYH_ASSERT_ARGS(SUCCEEDED(rootSignatureResult), "Failed to create D3D12 root signature. HRESULT: 0x%X", rootSignatureResult);
			if (FAILED(rootSignatureResult) || _rootSignature == nullptr)
				return;
		}

		else
		{
			if (commonPipelineResourceLayout == nullptr)
			{
				KEYH_ASSERT(false, "Pipeline creation requires an embedded shader root signature or an application-provided common shader resource layout.");
				return;
			}

			if (device->getOrCreateCommonRootSignature(*commonPipelineResourceLayout, _rootSignature) == false)
				return;
		}

		if (_rootSignature == nullptr)
		{
			KEYH_ASSERT(false, "Pipeline creation requires a valid embedded or common D3D12 root signature.");
			return;
		}

		HRESULT pipelineResult = E_INVALIDARG;
		switch (pipelineTemplate->getType())
		{
		case ERhiPipelineType::Graphics:
		{
			KEYH_ASSERT(pipelineTemplate->getRenderTargetFormats().size() <= D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT, "Render target count exceeds D3D12 maximum.");
			D3D12_INPUT_ELEMENT_DESC inputElements[D3D12_IA_VERTEX_INPUT_STRUCTURE_ELEMENT_COUNT] = {};
			D3D12_GRAPHICS_PIPELINE_STATE_DESC stateDesc = toD3D12GraphicsPipelineStateDesc(pipelineTemplate, shaderCache, inputElements, static_cast<uint32>(_countof(inputElements)));
			stateDesc.pRootSignature = _rootSignature.Get();
			pipelineResult = device->getNativeDevice()->CreateGraphicsPipelineState(&stateDesc, IID_PPV_ARGS(_pipelineState.GetAddressOf()));
			break;
		}
		case ERhiPipelineType::Compute:
		{
			D3D12_COMPUTE_PIPELINE_STATE_DESC stateDesc = {};
			stateDesc.pRootSignature = _rootSignature.Get();
			const ShaderBlob* computeShaderBlob = shaderCache->findShaderBlob(EShaderStage::Compute);
			if (computeShaderBlob == nullptr || computeShaderBlob->getShaderBlob().size() == 0)
			{
				KEYH_ASSERT(false, "D3D12 compute pipeline requires a non-empty compute shader blob.");
				return;
			}
			stateDesc.CS = toD3D12ShaderBytecode(computeShaderBlob->getShaderBlob());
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
