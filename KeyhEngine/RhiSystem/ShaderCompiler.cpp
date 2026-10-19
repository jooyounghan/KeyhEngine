#include "RhiSystemPch.h"
#include "ShaderCompiler.h"
#include "D3D12RhiConvert.h"
#include "VulkanRhiConvert.h"
#include "RhiShaderReflectLayout.h"

namespace keyh
{
#if defined(KEYH_SHADER_COMPILER_ENABLED)
	struct ShaderResourceBindingData
	{
		EDescriptorType _descriptorType = EDescriptorType::Count;
		uint32 _shaderRegister = 0;
		uint32 _registerSpace = 0;
		uint32 _bindCount = 0;
	};

	static void appendShaderResourceBinding(
		RhiShaderReflectLayout& shaderReflectLayout,
		EShaderStage shaderStage,
		const ShaderResourceBindingData& bindingData)
	{
		RhiShaderResourceBinding reflectedBinding;
		reflectedBinding._descriptorType = bindingData._descriptorType;
		reflectedBinding._shaderStage = shaderStage;
		reflectedBinding._shaderRegister = bindingData._shaderRegister;
		reflectedBinding._registerSpace = bindingData._registerSpace;
		reflectedBinding._bindCount = bindingData._bindCount;
		shaderReflectLayout.addBinding(reflectedBinding);
	}

	static bool reflectSpirvShaderLayout(const byte* spirvBinary, size_t spirvSize, EShaderStage shaderStage, RhiShaderReflectLayout* shaderReflectLayout)
	{
		KEYH_ASSERT_DEV(shaderReflectLayout != nullptr, "SPIR-V reflection output is required.");
		if (shaderReflectLayout == nullptr || spirvBinary == nullptr || spirvSize == 0)
			return false;

		SpvReflectShaderModule module = {};
		const SpvReflectResult createResult = spvReflectCreateShaderModule(spirvSize, spirvBinary, &module);
		if (createResult != SPV_REFLECT_RESULT_SUCCESS)
			return false;

		uint32 bindingCount = 0;
		SpvReflectResult enumerateResult = spvReflectEnumerateDescriptorBindings(&module, &bindingCount, nullptr);
		if (enumerateResult != SPV_REFLECT_RESULT_SUCCESS)
		{
			spvReflectDestroyShaderModule(&module);
			return false;
		}

		Vector<SpvReflectDescriptorBinding*> bindings;
		bindings.resize(bindingCount);
		enumerateResult = spvReflectEnumerateDescriptorBindings(&module, &bindingCount, bindings.data());
		if (enumerateResult != SPV_REFLECT_RESULT_SUCCESS)
		{
			spvReflectDestroyShaderModule(&module);
			return false;
		}

		bool isSupported = true;
		for (SpvReflectDescriptorBinding* binding : bindings)
		{
			EDescriptorType descriptorType = EDescriptorType::Count;
			if (toRhiDescriptorType(*binding, &descriptorType) == false)
			{
				isSupported = false;
				break;
			}

			ShaderResourceBindingData bindingData;
			bindingData._descriptorType = descriptorType;
			bindingData._shaderRegister = binding->binding;
			bindingData._registerSpace = binding->set;
			bindingData._bindCount = binding->count;
			appendShaderResourceBinding(*shaderReflectLayout, shaderStage, bindingData);
		}

		spvReflectDestroyShaderModule(&module);
		return isSupported;
	}

	static bool reflectDxilShaderLayout(
		IDxcResult* compileResult,
		IDxcUtils* dxcUtils,
		EShaderStage shaderStage,
		RhiShaderReflectLayout* shaderReflectLayout)
	{
		KEYH_ASSERT_DEV(compileResult != nullptr, "DXIL reflection requires a completed DXC result.");
		KEYH_ASSERT_DEV(dxcUtils != nullptr, "DXIL reflection requires initialized DXC utilities.");
		KEYH_ASSERT_DEV(shaderReflectLayout != nullptr, "DXIL reflection output is required.");
		if (compileResult == nullptr || dxcUtils == nullptr || shaderReflectLayout == nullptr)
			return false;

		Microsoft::WRL::ComPtr<IDxcBlob> reflectionBlob;
		const HRESULT reflectionOutputResult = compileResult->GetOutput(DXC_OUT_REFLECTION, IID_PPV_ARGS(&reflectionBlob), nullptr);
		if (FAILED(reflectionOutputResult) || reflectionBlob == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "DXC did not provide DXIL reflection output. HRESULT: 0x%X", reflectionOutputResult);
			return false;
		}

		DxcBuffer reflectionBuffer = {};
		reflectionBuffer.Ptr = reflectionBlob->GetBufferPointer();
		reflectionBuffer.Size = reflectionBlob->GetBufferSize();
		Microsoft::WRL::ComPtr<ID3D12ShaderReflection> shaderReflection;
		const HRESULT createReflectionResult = dxcUtils->CreateReflection(&reflectionBuffer, IID_PPV_ARGS(&shaderReflection));
		if (FAILED(createReflectionResult) || shaderReflection == nullptr)
		{
			KEYH_ASSERT_ARGS(false, "Failed to create DXIL shader reflection. HRESULT: 0x%X", createReflectionResult);
			return false;
		}

		D3D12_SHADER_DESC shaderDesc = {};
		const HRESULT shaderDescResult = shaderReflection->GetDesc(&shaderDesc);
		if (FAILED(shaderDescResult))
		{
			KEYH_ASSERT_ARGS(false, "Failed to read DXIL shader reflection description. HRESULT: 0x%X", shaderDescResult);
			return false;
		}

		for (uint32 bindingIndex = 0; bindingIndex < shaderDesc.BoundResources; ++bindingIndex)
		{
			D3D12_SHADER_INPUT_BIND_DESC bindingDesc = {};
			const HRESULT bindingDescResult = shaderReflection->GetResourceBindingDesc(bindingIndex, &bindingDesc);
			EDescriptorType descriptorType = EDescriptorType::Count;
			if (FAILED(bindingDescResult) || toRhiDescriptorType(bindingDesc, &descriptorType) == false)
			{
				KEYH_ASSERT_ARGS(false, "DXIL reflected a shader binding type that is not supported by RHI layout. Binding index: %u", bindingIndex);
				return false;
			}

			ShaderResourceBindingData bindingData;
			bindingData._descriptorType = descriptorType;
			bindingData._shaderRegister = bindingDesc.BindPoint;
			bindingData._registerSpace = bindingDesc.Space;
			bindingData._bindCount = bindingDesc.BindCount;
			appendShaderResourceBinding(*shaderReflectLayout, shaderStage, bindingData);
		}
		return true;
	}

    Microsoft::WRL::ComPtr<IDxcIncludeHandler> ShaderCompiler::_defaultIncludeHandler;

	void ShaderCompiler::initialize()
	{
		DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&_compiler));
		DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&_utils));

		if (_defaultIncludeHandler == nullptr)
		{
			_utils->CreateDefaultIncludeHandler(_defaultIncludeHandler.GetAddressOf());
		}
	}

    static StaticStringW getTargetProfile(EShaderStage shaderStage, const FlyweightStringW& shaderCompileVersion)
    {
        constexpr const wchar_t* shaderProfiles[] =
        {
            L"cs_", // Compute Shader
            L"vs_", // Vertex Shader
            L"ps_", // Pixel Shader
            L"hs_", // Hull Shader
            L"ds_", // Domain Shader
            L"gs_", // Geometry Shader
            L"as_", // Amplification Shader
            L"ms_"  // Mesh Shader
        };
		constexpr size_t shaderProfileLength = sizeof(L"xx_") / sizeof(wchar_t) - 1;

        const size_t shaderTypeIndex = static_cast<size_t>(shaderStage);
		StaticBuffer<wchar_t, 16> targetProfileBuffer;
		targetProfileBuffer.write(shaderProfiles[shaderTypeIndex], shaderProfileLength);
        targetProfileBuffer.write(shaderCompileVersion.c_str(), shaderCompileVersion.size());
        
        return StaticStringW(targetProfileBuffer.getBuffer(), targetProfileBuffer.size());
    }

    static void handleShaderCompileResult(HRESULT hr, IDxcResult* pResult)
    {
        KEYH_ASSERT_DEV(pResult != nullptr, "Compile Result must not nullptr");

        IDxcBlobUtf8* pErrors = nullptr;
        HRESULT logHr = pResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&pErrors), nullptr);

        bool isShaderCompileFailed = FAILED(hr);

        if (SUCCEEDED(logHr) && pErrors != nullptr)
        {
            if (pErrors->GetStringLength() > 0)
            {
                isShaderCompileFailed |= true;
                OutputDebugStringA(static_cast<const char*>(pErrors->GetBufferPointer()));
            }
            pErrors->Release();
        }

        if (isShaderCompileFailed)
        {
            KEYH_ASSERT_DEV(isShaderCompileFailed == false, "Shader compilation failed!");
        }
    }

    ShaderBinaryData ShaderCompiler::compileShader(
        const StaticStringW& shaderFilePath
        , const StaticStringW& shaderIncludePath
        , EShaderStage shaderStage
        , const StaticStringW& entryPoint
        , const StaticStringW& shaderCompileVersion
        , IDxcIncludeHandler* includeHandler /*= nullptr*/
		, bool isDevShader
		, bool isSpirv
	)
    {
        ShaderBinaryData shaderBinaryData;

        File file;
        if (!file.load(shaderFilePath.c_str()))
            return shaderBinaryData;

        DxcBuffer sourceBuffer = {};
        sourceBuffer.Ptr = file.getStringBuffer();;
        sourceBuffer.Size = file.getFileSize();
        sourceBuffer.Encoding = DXC_CP_UTF8;

        Vector<LPCWSTR> arguments;

        arguments.push_back(L"-I");
        arguments.push_back(shaderIncludePath.c_str());

        arguments.push_back(L"-E");
        arguments.push_back(entryPoint.c_str());

        arguments.push_back(L"-T");
        arguments.push_back(shaderCompileVersion.c_str());

		if (isSpirv)
		{
			arguments.push_back(L"-spirv");
			arguments.push_back(L"-fspv-target-env=vulkan1.2");
			arguments.push_back(L"-fvk-use-dx-layout");
		}

        if (isDevShader)
        {
            arguments.push_back(DXC_ARG_DEBUG);
        }
        else
        {
            arguments.push_back(DXC_ARG_OPTIMIZATION_LEVEL3);
        }

        Microsoft::WRL::ComPtr<IDxcResult> pResult;

        HRESULT hr = _compiler->Compile(
            &sourceBuffer,
            arguments.data(),
            static_cast<uint32_t>(arguments.size()),
            includeHandler,
            IID_PPV_ARGS(&pResult)
        );

        handleShaderCompileResult(hr, pResult.Get());
        
        pResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBinaryData._shaderCacheBlob), nullptr);
		if (shaderBinaryData._shaderCacheBlob == nullptr)
			return shaderBinaryData;
		if (isSpirv)
		{
			if (reflectSpirvShaderLayout(
				static_cast<const byte*>(shaderBinaryData._shaderCacheBlob->GetBufferPointer()),
				shaderBinaryData._shaderCacheBlob->GetBufferSize(), shaderStage, &shaderBinaryData._shaderReflectLayout) == false)
			{
				KEYH_ASSERT(false, "SPIRV-Reflect failed to map SPIR-V bindings to the common RHI layout.");
				return shaderBinaryData;
			}
		}
		else
		{
			if (reflectDxilShaderLayout(pResult.Get(), _utils.Get(), shaderStage, &shaderBinaryData._shaderReflectLayout) == false)
				return shaderBinaryData;
		}
		// Vulkan pipeline layouts are built by the application from SPIR-V resource requirements; DXC's serialized root signature is D3D12-specific.
		if (isSpirv == false && pResult->HasOutput(DXC_OUT_ROOT_SIGNATURE))
        {
            pResult->GetOutput(DXC_OUT_ROOT_SIGNATURE, IID_PPV_ARGS(&shaderBinaryData._rootSignatureCacheBlob), nullptr);
        }
        return shaderBinaryData;
    }
#endif
}
