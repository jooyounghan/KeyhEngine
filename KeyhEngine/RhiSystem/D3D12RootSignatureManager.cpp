#include "RhiSystemPch.h"
#include "D3D12RootSignatureManager.h"

#include "D3D12RhiConvert.h"
#include "RhiPipelineResourceLayout.h"

namespace keyh
{
	D3D12RootSignatureManager::D3D12RootSignatureManager(ID3D12Device* device)
		: _device(device)
	{
		KEYH_ASSERT(_device != nullptr, "A D3D12 device is required to create root signatures.");
	}

	ID3D12RootSignature* D3D12RootSignatureManager::getOrCreateRootSignature(
		const FlyweightStringA& layoutName
		, const RhiPipelineResourceLayout& layout
	)
	{
		if (_device == nullptr || layout.validate() == false)
		{
			KEYH_ASSERT(false, "A D3D12 device and valid pipeline resource layout are required to create a root signature.");
			return nullptr;
		}

		RootSignatureMap::FindResult findResult = _rootSignatures.find(layoutName);
		if (findResult.isFound())
			return findResult.value()->Get();

		const Vector<RhiPipelineResourceBinding>& bindings = layout.getBindings();
		const Vector<RhiPushConstantRange>& pushConstantRanges = layout.getPushConstantRanges();
		const uint32 parameterCount = static_cast<uint32>(bindings.size() + pushConstantRanges.size());
		Vector<D3D12_ROOT_PARAMETER1> rootParameters;
		rootParameters.resize(parameterCount);

		for (const RhiPipelineResourceBinding& binding : bindings)
		{
			D3D12_ROOT_PARAMETER1 parameter = {};
			parameter.ParameterType = D3D12RhiConverter::toD3D12RootDescriptorType(binding._descriptorType);
			parameter.Descriptor.ShaderRegister = binding._shaderRegister;
			parameter.Descriptor.RegisterSpace = binding._registerSpace;
			parameter.Descriptor.Flags = D3D12_ROOT_DESCRIPTOR_FLAG_NONE;
			parameter.ShaderVisibility = D3D12ShaderStageInfo::getInfo(binding._shaderStage)._visibility;
			rootParameters[binding._slot] = parameter;
		}

		for (const RhiPushConstantRange& range : pushConstantRanges)
		{
			D3D12_ROOT_PARAMETER1 parameter = {};
			parameter.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
			parameter.Constants.ShaderRegister = range._shaderRegister;
			parameter.Constants.RegisterSpace = range._registerSpace;
			parameter.Constants.Num32BitValues = range._valueCount;
			parameter.ShaderVisibility = D3D12ShaderStageInfo::getInfo(range._shaderStage)._visibility;
			rootParameters[range._slot] = parameter;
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
			return nullptr;
		}

		Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature;
		result = _device->CreateRootSignature(0, serializedRootSignature->GetBufferPointer(),
			serializedRootSignature->GetBufferSize(), IID_PPV_ARGS(rootSignature.GetAddressOf()));
		if (FAILED(result) || rootSignature == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create D3D12 root signature. HRESULT: 0x%X", result);
			return nullptr;
		}

		_rootSignatures.insert(layoutName, rootSignature);
		return rootSignature.Get();
	}
}
